/**
 * @file    parser.hpp
 * @brief   Stage 2: builds an AST from the token stream.
 *
 * Recursive descent parser. Operator precedence, lowest first:
 * OR, AND, NOT, comparison.
 */
#pragma once
#include <string>
#include <vector>
#include "ast.hpp"
#include "token.hpp"

class Parser {
public:
    /** @param t Token stream ending in TokenType::End. */
    explicit Parser(std::vector<Token> t) : tokens(std::move(t)) {}

    /**
     * @brief  Parses semicolon-separated statements.
     * @throws SqlError on the first syntax error.
     */
    std::vector<Statement> parseScript() {
        std::vector<Statement> out;
        while (current().type != TokenType::End) {
            if (accept(";")) continue;  // Allow empty statements.
            out.push_back(statement());
            if (current().type != TokenType::End) expect(";");
        }
        return out;
    }

private:
    std::vector<Token> tokens;
    size_t pos = 0;

    // ---- Token helpers ----------------------------------------------------

    const Token& current() const { return tokens[pos]; }

    /** @brief Consumes and returns the current token; never passes End. */
    Token take() {
        Token t = tokens[pos];
        if (t.type != TokenType::End) ++pos;
        return t;
    }

    /** @brief Tests for a keyword or symbol (never matches string contents). */
    bool check(const std::string& text) const {
        return (current().type == TokenType::Keyword || current().type == TokenType::Symbol) &&
               current().text == text;
    }

    /** @brief Consumes the token if it matches. */
    bool accept(const std::string& text) {
        if (!check(text)) return false;
        take();
        return true;
    }

    /** @brief Reports a syntax error at the current token. */
    [[noreturn]] void fail(const std::string& expected) const {
        throw SqlError("Syntax", "expected " + expected + " but found '" + current().text + "'",
                       current().line, current().col);
    }

    /** @brief Consumes a required keyword or symbol. */
    void expect(const std::string& text) {
        if (!accept(text)) fail("'" + text + "'");
    }

    /** @brief Consumes a required identifier. */
    Name name() {
        if (current().type != TokenType::Identifier) fail("a name");
        Token t = take();
        return {t.text, t.line, t.col};
    }

    // ---- Statements -------------------------------------------------------

    /** @brief Dispatches on the leading keyword. */
    Statement statement() {
        if (accept("SELECT")) return select();
        if (accept("INSERT")) return insert();
        if (accept("UPDATE")) return update();
        if (accept("DELETE")) return remove();
        if (accept("CREATE")) return create();
        fail("SELECT, INSERT, UPDATE, DELETE or CREATE");
    }

    SelectStmt select() {
        SelectStmt s;
        if (accept("*")) s.star = true;
        else do {
            Name n = name();
            s.columns.push_back(node(Expr::Kind::Column, n.text, Type::Null, n.line, n.col));
        } while (accept(","));
        expect("FROM");
        s.table = name();
        s.where = whereClause();
        if (accept("ORDER")) {
            expect("BY");
            do {
                OrderItem item;
                item.column = name();
                if (accept("DESC")) item.descending = true;
                else accept("ASC");  // Optional; ascending is the default.
                s.orderBy.push_back(item);
            } while (accept(","));
        }
        if (accept("LIMIT")) {
            if (current().type != TokenType::Integer) fail("a whole number");
            try { s.limit = std::stoll(current().text); }
            catch (const std::out_of_range&) { fail("a smaller number"); }
            take();
        }
        return s;
    }

    InsertStmt insert() {
        InsertStmt s;
        expect("INTO");
        s.table = name();
        if (accept("(")) {  // Optional column list.
            do s.columns.push_back(name()); while (accept(","));
            expect(")");
        }
        expect("VALUES");
        do {
            expect("(");
            std::vector<ExprPtr> row;
            do row.push_back(literal()); while (accept(","));
            expect(")");
            s.rows.push_back(std::move(row));
        } while (accept(","));
        return s;
    }

    UpdateStmt update() {
        UpdateStmt s;
        s.table = name();
        expect("SET");
        do {
            Assignment a;
            a.column = name();
            expect("=");
            a.value = operand();
            s.sets.push_back(std::move(a));
        } while (accept(","));
        s.where = whereClause();
        return s;
    }

    /** @brief Parses DELETE. */
    DeleteStmt remove() {
        DeleteStmt s;
        expect("FROM");
        s.table = name();
        s.where = whereClause();
        return s;
    }

    CreateStmt create() {
        CreateStmt s;
        expect("TABLE");
        s.table = name();
        expect("(");
        do {
            ColumnDef c;
            c.name = name();
            if (accept("INTEGER"))   c.type = Type::Integer;
            else if (accept("REAL")) c.type = Type::Real;
            else if (accept("TEXT")) c.type = Type::Text;
            else fail("INTEGER, REAL or TEXT");
            // Constraints may appear in any order. PRIMARY KEY implies NOT NULL.
            while (true) {
                if (accept("PRIMARY"))  { expect("KEY");  c.primaryKey = c.notNull = true; }
                else if (accept("NOT")) { expect("NULL"); c.notNull = true; }
                else break;
            }
            s.columns.push_back(c);
        } while (accept(","));
        expect(")");
        return s;
    }

    // ---- Expressions ------------------------------------------------------

    /** @brief Factory for expression nodes. */
    static ExprPtr node(Expr::Kind kind, std::string value, Type type, int line, int col,
                        ExprPtr left = nullptr, ExprPtr right = nullptr) {
        auto e = std::make_unique<Expr>();
        e->kind = kind;
        e->value = std::move(value);
        e->type = type;
        e->line = line;
        e->col = col;
        e->left = std::move(left);
        e->right = std::move(right);
        return e;
    }

    ExprPtr whereClause() { return accept("WHERE") ? orExpr() : nullptr; }

    ExprPtr orExpr() {
        ExprPtr left = andExpr();
        while (check("OR")) {
            Token op = take();
            ExprPtr right = andExpr();
            left = node(Expr::Kind::Binary, op.text, Type::Boolean, op.line, op.col,
                        std::move(left), std::move(right));
        }
        return left;
    }

    ExprPtr andExpr() {
        ExprPtr left = notExpr();
        while (check("AND")) {
            Token op = take();
            ExprPtr right = notExpr();
            left = node(Expr::Kind::Binary, op.text, Type::Boolean, op.line, op.col,
                        std::move(left), std::move(right));
        }
        return left;
    }

    ExprPtr notExpr() {
        if (!check("NOT")) return comparison();
        Token op = take();
        ExprPtr inner = notExpr();
        return node(Expr::Kind::Unary, "NOT", Type::Boolean, op.line, op.col, std::move(inner));
    }

    /** @brief Parses a comparison, IS [NOT] NULL, or a lone operand. */
    ExprPtr comparison() {
        ExprPtr left = operand();
        if (check("IS")) {
            Token op = take();
            std::string text = accept("NOT") ? "IS NOT NULL" : "IS NULL";
            expect("NULL");
            return node(Expr::Kind::Unary, text, Type::Boolean, op.line, op.col, std::move(left));
        }
        for (const char* symbol : {"=", "!=", "<>", "<", "<=", ">", ">="}) {
            if (!check(symbol)) continue;
            Token op = take();
            ExprPtr right = operand();
            return node(Expr::Kind::Binary, op.text, Type::Boolean, op.line, op.col,
                        std::move(left), std::move(right));
        }
        return left;
    }

    /** @brief Parses a parenthesised expression, column or literal. */
    ExprPtr operand() {
        if (accept("(")) {
            ExprPtr e = orExpr();
            expect(")");
            return e;
        }
        if (current().type == TokenType::Identifier) {
            Token t = take();
            return node(Expr::Kind::Column, t.text, Type::Null, t.line, t.col);
        }
        return literal();
    }

    /** @brief Parses a constant, including negative numbers. */
    ExprPtr literal() {
        int l = current().line, c = current().col;
        std::string sign = accept("-") ? "-" : "";
        TokenType t = current().type;
        if (t == TokenType::Integer)
            return node(Expr::Kind::Literal, sign + take().text, Type::Integer, l, c);
        if (t == TokenType::Float)
            return node(Expr::Kind::Literal, sign + take().text, Type::Real, l, c);
        if (sign.empty() && t == TokenType::String)
            return node(Expr::Kind::Literal, take().text, Type::Text, l, c);
        if (sign.empty() && accept("NULL"))
            return node(Expr::Kind::Literal, "NULL", Type::Null, l, c);
        fail("a value");
    }
};