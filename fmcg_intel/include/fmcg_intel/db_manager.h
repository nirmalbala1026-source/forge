#pragma once

#include <string>
#include <vector>
#include <functional>
#include <sqlite3.h>

namespace fmcg {

/**
 * @brief Lightweight RAII wrapper around SQLite3.
 */
class DbManager {
public:
    explicit DbManager(const std::string& db_path);
    ~DbManager();

    // Non-copyable
    DbManager(const DbManager&) = delete;
    DbManager& operator=(const DbManager&) = delete;

    // Movable
    DbManager(DbManager&& other) noexcept;
    DbManager& operator=(DbManager&& other) noexcept;

    /// Execute a SQL statement (INSERT / UPDATE / CREATE TABLE …).
    void execute(const std::string& sql);

    /// Run a SELECT query and invoke `row_cb` for every result row.
    /// The callback receives (column_count, column_values[], column_names[]).
    using RowCallback = std::function<void(int, char**, char**)>;
    void query(const std::string& sql, RowCallback row_cb);

    /// Convenience: initialise the default FMCG schema.
    void init_schema();

private:
    sqlite3* db_ = nullptr;
};

} // namespace fmcg
