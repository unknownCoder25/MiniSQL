/**
 * @file    token.hpp
 * @brief   Token definitions and the error type shared by all stages.
 */
#pragma once
#include <stdexcept>
#include <string>

/** @brief Lexical categories recognised by the lexer. */
enum class TokenType { Keyword, Identifier, Integer, Float, String, Symbol, End };

/** @brief A single lexical unit and its position in the source. */
struct Token {
    TokenType type;
    std::string text;   ///< Lexeme; keywords are normalised to upper case.
    int line;           ///< 1-based line number.
    int col;            ///< 1-based column number.
};

/**
 * @brief Exception raised by any pipeline stage.
 *
 * The message has the form "<stage> error at <line>:<col>: <details>".
 */
struct SqlError : std::runtime_error {
    SqlError(const std::string& stage, const std::string& msg, int line, int col)
        : std::runtime_error(stage + " error at " + std::to_string(line) + ":" +
                             std::to_string(col) + ": " + msg) {}
};