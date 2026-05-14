#include "fmcg_intel/db_manager.h"

#include <stdexcept>
#include <utility>

namespace fmcg {

DbManager::DbManager(const std::string& db_path) {
    int rc = sqlite3_open(db_path.c_str(), &db_);
    if (rc != SQLITE_OK) {
        std::string err = sqlite3_errmsg(db_);
        sqlite3_close(db_);
        db_ = nullptr;
        throw std::runtime_error("DbManager: cannot open database — " + err);
    }
}

DbManager::~DbManager() {
    if (db_) {
        sqlite3_close(db_);
    }
}

DbManager::DbManager(DbManager&& other) noexcept
    : db_(std::exchange(other.db_, nullptr))
{}

DbManager& DbManager::operator=(DbManager&& other) noexcept {
    if (this != &other) {
        if (db_) sqlite3_close(db_);
        db_ = std::exchange(other.db_, nullptr);
    }
    return *this;
}

void DbManager::execute(const std::string& sql) {
    char* err_msg = nullptr;
    int rc = sqlite3_exec(db_, sql.c_str(), nullptr, nullptr, &err_msg);
    if (rc != SQLITE_OK) {
        std::string err(err_msg);
        sqlite3_free(err_msg);
        throw std::runtime_error("DbManager::execute: " + err);
    }
}

void DbManager::query(const std::string& sql, RowCallback row_cb) {
    // Wrap the std::function in a C callback via a lambda
    auto c_callback = [](void* ctx, int argc, char** argv, char** col_names) -> int {
        auto* cb = static_cast<RowCallback*>(ctx);
        (*cb)(argc, argv, col_names);
        return 0;
    };

    char* err_msg = nullptr;
    int rc = sqlite3_exec(db_, sql.c_str(), c_callback, &row_cb, &err_msg);
    if (rc != SQLITE_OK) {
        std::string err(err_msg);
        sqlite3_free(err_msg);
        throw std::runtime_error("DbManager::query: " + err);
    }
}

void DbManager::init_schema() {
    execute(R"SQL(
        CREATE TABLE IF NOT EXISTS sales (
            id          INTEGER PRIMARY KEY AUTOINCREMENT,
            sku_id      TEXT    NOT NULL,
            date        TEXT    NOT NULL,
            units_sold  REAL    NOT NULL,
            revenue     REAL    NOT NULL,
            price       REAL    NOT NULL,
            region      TEXT,
            channel     TEXT,
            created_at  TEXT    DEFAULT (datetime('now'))
        );

        CREATE TABLE IF NOT EXISTS forecasts (
            id              INTEGER PRIMARY KEY AUTOINCREMENT,
            sku_id          TEXT    NOT NULL,
            target_date     TEXT    NOT NULL,
            predicted_units REAL    NOT NULL,
            confidence_low  REAL,
            confidence_high REAL,
            generated_at    TEXT    DEFAULT (datetime('now'))
        );

        CREATE INDEX IF NOT EXISTS idx_sales_sku   ON sales(sku_id);
        CREATE INDEX IF NOT EXISTS idx_sales_date  ON sales(date);
    )SQL");
}

} // namespace fmcg
