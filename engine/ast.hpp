/**
 * @file    ast.hpp
 * @brief   Abstract syntax tree produced by the parser.
 */
#pragma once
#include <memory>
#include <optional>
#include <string>
#include <variant>
#include <vector>

/** @brief Value types in MiniSQL. Boolean is used only by conditions. */
enum class Type { Integer, Real, Text, Boolean, Null };

/** @brief Returns the SQL spelling of a type, for error messages. */
inline std::string typeName(Type t) {
    switch (t) {
        case Type::Integer: return "INTEGER";
        case Type::Real:    return "REAL";
        case Type::Text:    return "TEXT";
        case Type::Boolean: return "BOOLEAN";
        default:            return "NULL";
    }
}

/** @brief A table or column name with its source position. */
struct Name {
    std::string text;
    int line = 0, col = 0;
};

/** @brief Node of an expression tree. */
struct Expr {
    enum class Kind { Literal, Column, Unary, Binary };
    Kind kind;
    std::string value;              ///< Literal text, column name or operator.
    Type type = Type::Null;         ///< Column types are filled in by analysis.
    int line = 0, col = 0;
    std::unique_ptr<Expr> left;     ///< Operand of a unary or binary node.
    std::unique_ptr<Expr> right;    ///< Second operand of a binary node.
};
using ExprPtr = std::unique_ptr<Expr>;

// Clause-level building blocks.
struct OrderItem  { Name column; bool descending = false; };
struct Assignment { Name column; ExprPtr value; };
struct ColumnDef  { Name name; Type type; bool primaryKey = false; bool notNull = false; };

/** @brief SELECT ... FROM ... [WHERE] [ORDER BY] [LIMIT] */
struct SelectStmt {
    Name table;
    bool star = false;              ///< True for SELECT *.
    std::vector<ExprPtr> columns;
    ExprPtr where;                  ///< Null when there is no WHERE clause.
    std::vector<OrderItem> orderBy;
    std::optional<long long> limit;
};

/** @brief INSERT INTO table [(columns)] VALUES (...), ... */
struct InsertStmt {
    Name table;
    std::vector<Name> columns;      ///< Empty means all columns, in order.
    std::vector<std::vector<ExprPtr>> rows;
};

/** @brief UPDATE table SET column = value, ... [WHERE] */
struct UpdateStmt { Name table; std::vector<Assignment> sets; ExprPtr where; };

/** @brief DELETE FROM table [WHERE] */
struct DeleteStmt { Name table; ExprPtr where; };

/** @brief CREATE TABLE table (column definitions) */
struct CreateStmt { Name table; std::vector<ColumnDef> columns; };

/** @brief Any supported statement. */
using Statement = std::variant<SelectStmt, InsertStmt, UpdateStmt, DeleteStmt, CreateStmt>;