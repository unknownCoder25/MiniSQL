/**
 * @file    semantic.hpp
 * @brief   Stage 3: validates the AST against the catalog.
 *
 * Checks that names exist, types are compatible and constraints are respected.
 */
#pragma once
#include <set>
#include <string>
#include <variant>
#include "ast.hpp"
#include "catalog.hpp"
#include "token.hpp"

class SemanticAnalyzer {
public:
    explicit SemanticAnalyzer(Catalog& c) : catalog(c) {}

    /**
     * @brief  Validates one statement and annotates its AST.
     * @note   CREATE TABLE also registers the new schema in the catalog.
     * @throws SqlError on the first semantic error.
     */
    void analyze(Statement& statement) {
        std::visit([this](auto& s) { check(s); }, statement);
    }

private:
    Catalog& catalog;

    // ---- Helpers ----------------------------------------------------------

    [[noreturn]] static void fail(const std::string& msg, int line, int col) {
        throw SqlError("Semantic", msg, line, col);
    }

    /** @brief Resolves a table name or reports an error. */
    const Table& table(const Name& n) const {
        const Table* t = catalog.find(n.text);
        if (!t) fail("table '" + n.text + "' does not exist", n.line, n.col);
        return *t;
    }

    /** @brief Resolves a column name or reports an error. */
    static const Column& column(const Table& t, const std::string& name, int line, int col) {
        const Column* c = t.find(name);
        if (!c) fail("column '" + name + "' does not exist in " + t.name, line, col);
        return *c;
    }

    static bool numeric(Type t) { return t == Type::Integer || t == Type::Real; }

    /** @brief Recursively type-checks an expression and returns its type. */
    static Type typeOf(Expr& e, const Table& t) {
        if (e.kind == Expr::Kind::Literal) return e.type;
        if (e.kind == Expr::Kind::Column)
            return e.type = column(t, e.value, e.line, e.col).type;

        Type l = typeOf(*e.left, t);
        if (e.kind == Expr::Kind::Unary) {
            if (e.value == "NOT" && l != Type::Boolean)
                fail("NOT needs a condition", e.line, e.col);
            return Type::Boolean;
        }

        Type r = typeOf(*e.right, t);
        if (e.value == "AND" || e.value == "OR") {
            if (l != Type::Boolean || r != Type::Boolean)
                fail(e.value + " needs a condition on both sides", e.line, e.col);
            return Type::Boolean;
        }
        // MiniSQL deliberately rejects "= NULL", which is a common mistake.
        if (l == Type::Null || r == Type::Null)
            fail("use IS NULL or IS NOT NULL to test for NULL", e.line, e.col);
        // INTEGER and REAL are mutually comparable.
        if (l != r && !(numeric(l) && numeric(r)))
            fail("cannot compare " + typeName(l) + " with " + typeName(r), e.line, e.col);
        if (l == Type::Boolean && e.value != "=" && e.value != "!=" && e.value != "<>")
            fail("conditions cannot be ordered", e.line, e.col);
        return Type::Boolean;
    }

    /** @brief Ensures an optional WHERE clause is a condition. */
    static void checkWhere(const ExprPtr& where, const Table& t) {
        if (where && typeOf(*where, t) != Type::Boolean)
            fail("WHERE needs a condition", where->line, where->col);
    }

    /** @brief Ensures a value may be stored in the target column. */
    static void checkAssign(const Column& target, Expr& value, const Table& t) {
        Type from = typeOf(value, t);
        if (from == Type::Null) {
            // Column references are never typed NULL, so this is the NULL literal.
            if (target.notNull || target.primaryKey)
                fail("column '" + target.name + "' cannot be NULL", value.line, value.col);
            return;
        }
        // The only implicit conversion is INTEGER to REAL.
        if (from != target.type && !(target.type == Type::Real && from == Type::Integer))
            fail("column '" + target.name + "' is " + typeName(target.type) +
                 ", got " + typeName(from), value.line, value.col);
    }

    // ---- Statement checks -------------------------------------------------

    void check(SelectStmt& s) {
        const Table& t = table(s.table);
        if (s.star) {
            // Expand * into explicit columns to simplify later execution.
            s.columns.clear();
            for (const auto& c : t.columns) {
                auto e = std::make_unique<Expr>();
                e->kind = Expr::Kind::Column;
                e->value = c.name;
                s.columns.push_back(std::move(e));
            }
        }
        for (auto& e : s.columns) typeOf(*e, t);
        checkWhere(s.where, t);
        for (const auto& o : s.orderBy)
            column(t, o.column.text, o.column.line, o.column.col);
    }

    void check(InsertStmt& s) {
        const Table& t = table(s.table);
        std::vector<const Column*> targets;  // Destination of each value.
        std::set<std::string> seen;
        if (s.columns.empty()) {
            for (const auto& c : t.columns) targets.push_back(&c);
        } else {
            for (const auto& n : s.columns) {
                targets.push_back(&column(t, n.text, n.line, n.col));
                if (!seen.insert(lower(n.text)).second)
                    fail("column '" + n.text + "' listed twice", n.line, n.col);
            }
            // Omitted columns become NULL, so required ones must be listed.
            for (const auto& c : t.columns)
                if ((c.notNull || c.primaryKey) && !seen.count(lower(c.name)))
                    fail("missing value for required column '" + c.name + "'",
                         s.table.line, s.table.col);
        }
        for (auto& row : s.rows) {
            if (row.size() != targets.size())
                fail("expected " + std::to_string(targets.size()) + " values, got " +
                     std::to_string(row.size()), row[0]->line, row[0]->col);
            for (size_t i = 0; i < row.size(); ++i) checkAssign(*targets[i], *row[i], t);
        }
    }

    void check(UpdateStmt& s) {
        const Table& t = table(s.table);
        std::set<std::string> seen;
        for (auto& a : s.sets) {
            const Column& c = column(t, a.column.text, a.column.line, a.column.col);
            if (!seen.insert(lower(c.name)).second)
                fail("column '" + c.name + "' set twice", a.column.line, a.column.col);
            checkAssign(c, *a.value, t);
        }
        checkWhere(s.where, t);
    }

    void check(DeleteStmt& s) { checkWhere(s.where, table(s.table)); }

    void check(CreateStmt& s) {
        if (catalog.find(s.table.text))
            fail("table '" + s.table.text + "' already exists", s.table.line, s.table.col);
        Table t{s.table.text, {}};
        bool hasKey = false;
        for (const auto& d : s.columns) {
            if (t.find(d.name.text))
                fail("duplicate column '" + d.name.text + "'", d.name.line, d.name.col);
            if (d.primaryKey && hasKey)
                fail("only one PRIMARY KEY is supported", d.name.line, d.name.col);
            hasKey = hasKey || d.primaryKey;
            t.columns.push_back({d.name.text, d.type, d.primaryKey, d.notNull});
        }
        catalog.add(t);
    }
};