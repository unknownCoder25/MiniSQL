/**
 * @file    pipeline.hpp
 * @brief   Runs lexing, parsing and semantic analysis in order.
 */
#pragma once
#include <string>
#include <vector>
#include "lexer.hpp"
#include "parser.hpp"
#include "semantic.hpp"

/** @brief Outcome of compiling a SQL script. */
struct PipelineResult {
    bool ok = false;
    std::vector<Statement> statements;  ///< Checked ASTs; empty on failure.
    std::string error;                  ///< Empty on success.
};

/**
 * @brief  Compiles a script atomically.
 *
 * The catalog is updated only if every statement passes.
 */
inline PipelineResult compileSql(const std::string& sql, Catalog& catalog) {
    PipelineResult result;
    try {
        Parser parser(Lexer(sql).tokenize());
        result.statements = parser.parseScript();
        Catalog draft = catalog;  // Work on a copy until everything passes.
        SemanticAnalyzer analyzer(draft);
        for (auto& s : result.statements) analyzer.analyze(s);
        catalog = draft;
        result.ok = true;
    } catch (const SqlError& e) {
        result.statements.clear();
        result.error = e.what();
    }
    return result;
}