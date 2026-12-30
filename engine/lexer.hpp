/**
 * @file    lexer.hpp
 * @brief   Stage 1: converts SQL source text into a token stream.
 */
#pragma once
#include <cctype>
#include <set>
#include <string>
#include <vector>
#include "token.hpp"

/** @brief Hand-written scanner for the MiniSQL dialect. */
class Lexer {
public:
    explicit Lexer(std::string source) : src(std::move(source)) {}

    /**
     * @brief  Scans the whole input.
     * @return All tokens, always terminated by a TokenType::End token.
     * @throws SqlError on an invalid character, number or string.
     */
    std::vector<Token> tokenize() {
        std::vector<Token> out;
        while (true) {
            skipSpaceAndComments();
            int l = line, c = col;  // Remember where this token starts.
            if (pos >= src.size()) {
                out.push_back({TokenType::End, "<end>", l, c});
                return out;
            }
            // The first character determines the kind of token.
            char ch = peek();
            if (isAlpha(ch) || ch == '_') out.push_back(word(l, c));
            else if (isDigit(ch))         out.push_back(number(l, c));
            else if (ch == '\'')          out.push_back(stringLiteral(l, c));
            else                          out.push_back(symbol(l, c));
        }
    }

private:
    std::string src;
    size_t pos = 0;
    int line = 1, col = 1;

    // The casts avoid undefined behaviour for non-ASCII characters.
    static bool isAlpha(char c) { return std::isalpha(static_cast<unsigned char>(c)) != 0; }
    static bool isDigit(char c) { return std::isdigit(static_cast<unsigned char>(c)) != 0; }

    /** @brief Looks ahead without consuming; returns '\0' past the end. */
    char peek(size_t ahead = 0) const {
        return pos + ahead < src.size() ? src[pos + ahead] : '\0';
    }

    /** @brief Consumes one character and updates the source position. */
    char advance() {
        char c = src[pos++];
        if (c == '\n') { ++line; col = 1; } else ++col;
        return c;
    }

    /** @brief Skips whitespace and "--" line comments. */
    void skipSpaceAndComments() {
        while (pos < src.size()) {
            if (std::isspace(static_cast<unsigned char>(peek()))) advance();
            else if (peek() == '-' && peek(1) == '-')
                while (pos < src.size() && peek() != '\n') advance();
            else break;
        }
    }

    /** @brief Scans a keyword or identifier. Keywords are case-insensitive. */
    Token word(int l, int c) {
        static const std::set<std::string> keywords = {
            "SELECT", "FROM", "WHERE", "INSERT", "INTO", "VALUES", "UPDATE", "SET",
            "DELETE", "CREATE", "TABLE", "ORDER", "BY", "ASC", "DESC", "LIMIT",
            "AND", "OR", "NOT", "NULL", "IS", "INTEGER", "REAL", "TEXT",
            "PRIMARY", "KEY"};
        std::string text, upper;
        while (isAlpha(peek()) || isDigit(peek()) || peek() == '_') text += advance();
        for (char ch : text)
            upper += static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
        if (keywords.count(upper)) return {TokenType::Keyword, upper, l, c};
        return {TokenType::Identifier, text, l, c};
    }

    /** @brief Scans an integer or decimal literal. */
    Token number(int l, int c) {
        std::string text;
        TokenType type = TokenType::Integer;
        while (isDigit(peek())) text += advance();
        if (peek() == '.' && isDigit(peek(1))) {
            type = TokenType::Float;
            text += advance();
            while (isDigit(peek())) text += advance();
        }
        // Reject input such as "12abc".
        if (isAlpha(peek()) || peek() == '_')
            throw SqlError("Lexical", "invalid number", l, c);
        return {type, text, l, c};
    }

    /** @brief Scans a single-quoted string; the quotes are not stored. */
    Token stringLiteral(int l, int c) {
        advance();  // Opening quote.
        std::string text;
        while (pos < src.size()) {
            char ch = advance();
            if (ch != '\'') text += ch;
            else if (peek() == '\'') text += advance();  // '' is an escaped quote.
            else return {TokenType::String, text, l, c};
        }
        throw SqlError("Lexical", "unterminated string", l, c);
    }

    /** @brief Scans operators and punctuation, longest match first. */
    Token symbol(int l, int c) {
        std::string two = {peek(), peek(1)};
        if (two == "<=" || two == ">=" || two == "!=" || two == "<>") {
            advance();
            advance();
            return {TokenType::Symbol, two, l, c};
        }
        char ch = advance();
        if (std::string("=<>(),;*-").find(ch) == std::string::npos)
            throw SqlError("Lexical", std::string("unexpected character '") + ch + "'", l, c);
        return {TokenType::Symbol, std::string(1, ch), l, c};
    }
};