/**
 * @file    catalog.hpp
 * @brief   In-memory schema registry. Stores no row data.
 */
#pragma once
#include <cctype>
#include <map>
#include <string>
#include <vector>
#include "ast.hpp"

/** @brief Lower-cases a name for case-insensitive comparison. */
inline std::string lower(std::string s) {
    for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

/** @brief Column metadata. */
struct Column {
    std::string name;
    Type type;
    bool primaryKey = false;
    bool notNull = false;
};

/** @brief Table metadata. */
struct Table {
    std::string name;
    std::vector<Column> columns;

    /** @return The matching column, or nullptr if there is none. */
    const Column* find(const std::string& column) const {
        for (const auto& c : columns)
            if (lower(c.name) == lower(column)) return &c;
        return nullptr;
    }
};

/** @brief Collection of table schemas, keyed case-insensitively. */
class Catalog {
public:
    /** @brief Registers a table, replacing any with the same name. */
    void add(const Table& t) { tables[lower(t.name)] = t; }

    /** @return The matching table, or nullptr if there is none. */
    const Table* find(const std::string& name) const {
        auto it = tables.find(lower(name));
        return it == tables.end() ? nullptr : &it->second;
    }

private:
    std::map<std::string, Table> tables;
};