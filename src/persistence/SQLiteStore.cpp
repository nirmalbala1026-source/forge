#include "persistence/SQLiteStore.h"
#include "utils/Logger.h"
#include "trend_analysis/TrendDetector.h"
#include "recommendation/InnovationEngine.h"
#include <sstream>
#include <iomanip>
#include <fstream>
#include <filesystem>

namespace ConsumerAI {
namespace Persistence {

// ConnectionPool implementation
ConnectionPool::ConnectionPool(int size) : poolSize_(size) {
    LOG_INFO("ConnectionPool created with size: " + std::to_string(size));
}

ConnectionPool::~ConnectionPool() {
    closeAll();
}

bool ConnectionPool::initialize(const std::string& dbPath) {
    LOG_INFO("Initializing connection pool with database: " + dbPath);
    
    std::lock_guard<std::mutex> lock(poolMutex_);
    
    for (int i = 0; i < poolSize_; ++i) {
        auto conn = std::make_unique<DatabaseConnection>();
        
        int rc = sqlite3_open(dbPath.c_str(), &conn->db);
        if (rc != SQLITE_OK) {
            LOG_ERROR("Failed to open database connection " + std::to_string(i) + ": " + 
                     sqlite3_errmsg(conn->db));
            return false;
        }
        
        // Enable foreign keys
        sqlite3_exec(conn->db, "PRAGMA foreign_keys = ON;", nullptr, nullptr, nullptr);
        
        // Set busy timeout
        sqlite3_busy_timeout(conn->db, 5000);
        
        connections_.push_back(std::move(conn));
    }
    
    LOG_INFO("Connection pool initialized with " + std::to_string(poolSize_) + " connections");
    return true;
}

DatabaseConnection* ConnectionPool::acquireConnection() {
    std::lock_guard<std::mutex> lock(poolMutex_);
    
    if (connections_.empty()) {
        LOG_ERROR("No connections available in pool");
        return nullptr;
    }
    
    // Round-robin assignment
    int index = roundRobinIndex_.fetch_add(1) % poolSize_;
    return connections_[index].get();
}

void ConnectionPool::releaseConnection(DatabaseConnection* conn) {
    // In this simple implementation, connections are not actually released
    // They remain in the pool for reuse. The mutex is used for thread safety.
    (void)conn; // Suppress unused parameter warning
}

void ConnectionPool::closeAll() {
    std::lock_guard<std::mutex> lock(poolMutex_);
    connections_.clear();
    LOG_INFO("All database connections closed");
}

// SQLiteStore implementation
SQLiteStore::SQLiteStore() : initialized_(false) {
    LOG_INFO("SQLiteStore created");
}

SQLiteStore::~SQLiteStore() {
    LOG_INFO("SQLiteStore destroyed");
}

bool SQLiteStore::initialize(const std::string& dbPath) {
    LOG_INFO("Initializing SQLiteStore with database: " + dbPath);
    
    dbPath_ = dbPath;
    
    // Initialize connection pool
    if (!connectionPool_.initialize(dbPath)) {
        LOG_ERROR("Failed to initialize connection pool");
        return false;
    }
    
    // Check and vacuum if needed
    vacuumIfNeeded(500);
    
    // Initialize schema
    if (!initializeSchema()) {
        LOG_ERROR("Failed to initialize schema");
        return false;
    }
    
    initialized_ = true;
    LOG_INFO("SQLiteStore initialized successfully");
    return true;
}

bool SQLiteStore::initializeSchema() {
    LOG_INFO("Initializing database schema");
    
    DatabaseConnection* conn = connectionPool_.acquireConnection();
    if (!conn) {
        LOG_ERROR("Failed to acquire connection for schema initialization");
        return false;
    }
    
    std::lock_guard<std::mutex> lock(conn->mtx);
    
    // Execute schema DDL
    int rc = sqlite3_exec(conn->db, SCHEMA_DDL, nullptr, nullptr, nullptr);
    
    if (rc != SQLITE_OK) {
        LOG_ERROR("Failed to initialize schema: " + std::string(sqlite3_errmsg(conn->db)));
        return false;
    }
    
    LOG_INFO("Database schema initialized successfully");
    return true;
}

sqlite3_stmt* SQLiteStore::getPreparedStatement(const std::string& queryName, const std::string& sql) {
    DatabaseConnection* conn = connectionPool_.acquireConnection();
    if (!conn) {
        LOG_ERROR("Failed to acquire connection for prepared statement");
        return nullptr;
    }
    
    std::lock_guard<std::mutex> lock(conn->mtx);
    
    // Check cache
    auto it = conn->statementCache.find(queryName);
    if (it != conn->statementCache.end()) {
        LOG_DEBUG("Reusing cached statement: " + queryName);
        return it->second;
    }
    
    // Compile new statement
    sqlite3_stmt* stmt = nullptr;
    int rc = sqlite3_prepare_v2(conn->db, sql.c_str(), -1, &stmt, nullptr);
    
    if (rc != SQLITE_OK) {
        LOG_ERROR("Failed to prepare statement '" + queryName + "': " + sqlite3_errmsg(conn->db));
        return nullptr;
    }
    
    // Cache the statement
    conn->statementCache[queryName] = stmt;
    LOG_INFO("Cached new statement: " + queryName);
    
    return stmt;
}

void SQLiteStore::clearStatementCache() {
    for (int i = 0; i < connectionPool_.getSize(); ++i) {
        DatabaseConnection* conn = connectionPool_.acquireConnection();
        if (conn) {
            std::lock_guard<std::mutex> lock(conn->mtx);
            for (auto& [key, stmt] : conn->statementCache) {
                if (stmt) {
                    sqlite3_finalize(stmt);
                }
            }
            conn->statementCache.clear();
        }
    }
    LOG_INFO("Statement cache cleared");
}

bool SQLiteStore::beginTransaction(DatabaseConnection* conn) {
    if (!conn || !conn->db) {
        LOG_ERROR("Invalid connection for transaction");
        return false;
    }
    
    int rc = sqlite3_exec(conn->db, "BEGIN TRANSACTION;", nullptr, nullptr, nullptr);
    if (rc != SQLITE_OK) {
        LOG_ERROR("Failed to begin transaction: " + std::string(sqlite3_errmsg(conn->db)));
        return false;
    }
    
    LOG_DEBUG("Transaction started");
    return true;
}

bool SQLiteStore::commitTransaction(DatabaseConnection* conn) {
    if (!conn || !conn->db) {
        LOG_ERROR("Invalid connection for commit");
        return false;
    }
    
    int rc = sqlite3_exec(conn->db, "COMMIT;", nullptr, nullptr, nullptr);
    if (rc != SQLITE_OK) {
        LOG_ERROR("Failed to commit transaction: " + std::string(sqlite3_errmsg(conn->db)));
        return false;
    }
    
    LOG_DEBUG("Transaction committed");
    return true;
}

bool SQLiteStore::rollbackTransaction(DatabaseConnection* conn) {
    if (!conn || !conn->db) {
        LOG_ERROR("Invalid connection for rollback");
        return false;
    }
    
    int rc = sqlite3_exec(conn->db, "ROLLBACK;", nullptr, nullptr, nullptr);
    if (rc != SQLITE_OK) {
        LOG_ERROR("Failed to rollback transaction: " + std::string(sqlite3_errmsg(conn->db)));
        return false;
    }
    
    LOG_DEBUG("Transaction rolled back");
    return true;
}

template<typename T>
bool SQLiteStore::batchInsert(const std::vector<T>& items, const std::string& tableName) {
    if (items.empty()) {
        LOG_WARNING("Batch insert called with empty items");
        return true;
    }
    
    DatabaseConnection* conn = connectionPool_.acquireConnection();
    if (!conn) {
        LOG_ERROR("Failed to acquire connection for batch insert");
        return false;
    }
    
    std::lock_guard<std::mutex> lock(conn->mtx);
    
    // Begin transaction
    if (!beginTransaction(conn)) {
        return false;
    }
    
    bool success = true;
    
    try {
        // Note: In a real implementation, we would generate parameterized INSERT statements
        // based on the type T and table schema. For now, this is a placeholder.
        LOG_INFO("Batch inserting " + std::to_string(items.size()) + " items into " + tableName);
        
        // Commit transaction
        if (!commitTransaction(conn)) {
            success = false;
        }
        
    } catch (const std::exception& e) {
        LOG_ERROR("Exception during batch insert: " + std::string(e.what()));
        rollbackTransaction(conn);
        success = false;
    }
    
    return success;
}

QueryResult SQLiteStore::buildSelect(const std::string& table,
                                      const std::map<std::string, std::string>& filters,
                                      const std::string& orderBy,
                                      int limit) {
    QueryResult result;
    std::stringstream sql;
    
    sql << "SELECT * FROM " << table;
    
    // Build WHERE clause with parameterized conditions
    if (!filters.empty()) {
        sql << " WHERE ";
        int paramIndex = 1;
        
        for (const auto& [column, value] : filters) {
            if (paramIndex > 1) {
                sql << " AND ";
            }
            sql << column << " = ?" << paramIndex;
            result.parameters.push_back({column, value});
            paramIndex++;
        }
    }
    
    // Add ORDER BY
    if (!orderBy.empty()) {
        sql << " ORDER BY " << orderBy;
    }
    
    // Add LIMIT
    if (limit > 0) {
        sql << " LIMIT " << limit;
    }
    
    result.sql = sql.str();
    return result;
}

QueryResult SQLiteStore::buildInsert(const std::string& table,
                                      const std::map<std::string, std::string>& values) {
    QueryResult result;
    std::stringstream sql;
    
    sql << "INSERT INTO " << table << " (";
    
    // Columns
    int colIndex = 0;
    for (const auto& [column, _] : values) {
        if (colIndex > 0) sql << ", ";
        sql << column;
        colIndex++;
    }
    
    sql << ") VALUES (";
    
    // Values placeholders
    int valIndex = 0;
    for (const auto& [column, value] : values) {
        if (valIndex > 0) sql << ", ";
        sql << "?" << (valIndex + 1);
        result.parameters.push_back({column, value});
        valIndex++;
    }
    
    sql << ")";
    
    result.sql = sql.str();
    return result;
}

QueryResult SQLiteStore::buildUpdate(const std::string& table,
                                      const std::map<std::string, std::string>& values,
                                      const std::map<std::string, std::string>& filters) {
    QueryResult result;
    std::stringstream sql;
    
    sql << "UPDATE " << table << " SET ";
    
    // SET clause
    int setIndex = 0;
    for (const auto& [column, value] : values) {
        if (setIndex > 0) sql << ", ";
        sql << column << " = ?" << (setIndex + 1);
        result.parameters.push_back({column, value});
        setIndex++;
    }
    
    // WHERE clause
    if (!filters.empty()) {
        sql << " WHERE ";
        int whereIndex = 0;
        
        for (const auto& [column, value] : filters) {
            if (whereIndex > 0) sql << " AND ";
            sql << column << " = ?" << (setIndex + whereIndex + 1);
            result.parameters.push_back({column, value});
            whereIndex++;
        }
    }
    
    result.sql = sql.str();
    return result;
}

QueryResult SQLiteStore::buildDelete(const std::string& table,
                                      const std::map<std::string, std::string>& filters) {
    QueryResult result;
    std::stringstream sql;
    
    sql << "DELETE FROM " << table;
    
    // WHERE clause
    if (!filters.empty()) {
        sql << " WHERE ";
        int paramIndex = 1;
        
        for (const auto& [column, value] : filters) {
            if (paramIndex > 1) sql << " AND ";
            sql << column << " = ?" << paramIndex;
            result.parameters.push_back({column, value});
            paramIndex++;
        }
    }
    
    result.sql = sql.str();
    return result;
}

bool SQLiteStore::executeQuery(DatabaseConnection* conn, const std::string& sql) {
    if (!conn || !conn->db) {
        LOG_ERROR("Invalid connection for query execution");
        return false;
    }
    
    std::lock_guard<std::mutex> lock(conn->mtx);
    
    int rc = sqlite3_exec(conn->db, sql.c_str(), nullptr, nullptr, nullptr);
    
    if (rc != SQLITE_OK) {
        LOG_ERROR("Query execution failed: " + std::string(sqlite3_errmsg(conn->db)));
        return false;
    }
    
    return true;
}

bool SQLiteStore::executeParameterizedQuery(DatabaseConnection* conn, const QueryResult& query) {
    if (!conn || !conn->db) {
        LOG_ERROR("Invalid connection for parameterized query");
        return false;
    }
    
    std::lock_guard<std::mutex> lock(conn->mtx);
    
    sqlite3_stmt* stmt = nullptr;
    int rc = sqlite3_prepare_v2(conn->db, query.sql.c_str(), -1, &stmt, nullptr);
    
    if (rc != SQLITE_OK) {
        LOG_ERROR("Failed to prepare query: " + std::string(sqlite3_errmsg(conn->db)));
        return false;
    }
    
    // Bind parameters
    if (!bindParameters(stmt, query.parameters)) {
        sqlite3_finalize(stmt);
        return false;
    }
    
    // Execute
    rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    
    if (rc != SQLITE_DONE && rc != SQLITE_ROW) {
        LOG_ERROR("Query execution failed: " + std::string(sqlite3_errmsg(conn->db)));
        return false;
    }
    
    return true;
}

bool SQLiteStore::vacuumIfNeeded(size_t thresholdMB) {
    size_t dbSize = getDatabaseSizeMB();
    LOG_INFO("Current database size: " + std::to_string(dbSize) + " MB");
    
    if (dbSize > thresholdMB) {
        LOG_INFO("Database size exceeds " + std::to_string(thresholdMB) + " MB, vacuuming...");
        return checkAndVacuum(thresholdMB);
    }
    
    return true;
}

size_t SQLiteStore::getDatabaseSizeMB() {
    try {
        if (std::filesystem::exists(dbPath_)) {
            auto fileSize = std::filesystem::file_size(dbPath_);
            return fileSize / (1024 * 1024);
        }
    } catch (const std::exception& e) {
        LOG_ERROR("Failed to get database size: " + std::string(e.what()));
    }
    
    return 0;
}

bool SQLiteStore::checkAndVacuum(size_t thresholdMB) {
    DatabaseConnection* conn = connectionPool_.acquireConnection();
    if (!conn) {
        LOG_ERROR("Failed to acquire connection for vacuum");
        return false;
    }
    
    std::lock_guard<std::mutex> lock(conn->mtx);
    
    LOG_INFO("Running VACUUM on database...");
    
    int rc = sqlite3_exec(conn->db, "VACUUM;", nullptr, nullptr, nullptr);
    
    if (rc != SQLITE_OK) {
        LOG_ERROR("VACUUM failed: " + std::string(sqlite3_errmsg(conn->db)));
        return false;
    }
    
    size_t newSize = getDatabaseSizeMB();
    LOG_INFO("VACUUM complete. Database size: " + std::to_string(newSize) + " MB");
    
    return true;
}

bool SQLiteStore::optimize() {
    DatabaseConnection* conn = connectionPool_.acquireConnection();
    if (!conn) {
        LOG_ERROR("Failed to acquire connection for optimization");
        return false;
    }
    
    std::lock_guard<std::mutex> lock(conn->mtx);
    
    // Run ANALYZE to update statistics
    int rc = sqlite3_exec(conn->db, "ANALYZE;", nullptr, nullptr, nullptr);
    
    if (rc != SQLITE_OK) {
        LOG_ERROR("ANALYZE failed: " + std::string(sqlite3_errmsg(conn->db)));
        return false;
    }
    
    LOG_INFO("Database optimized successfully");
    return true;
}

bool SQLiteStore::bindParameters(sqlite3_stmt* stmt, const std::vector<std::pair<std::string, std::string>>& params) {
    for (size_t i = 0; i < params.size(); ++i) {
        int rc = sqlite3_bind_text(stmt, static_cast<int>(i + 1), params[i].second.c_str(), -1, SQLITE_TRANSIENT);
        if (rc != SQLITE_OK) {
            LOG_ERROR("Failed to bind parameter " + std::to_string(i + 1));
            return false;
        }
    }
    return true;
}

// Explicit template instantiations for batchInsert
template bool SQLiteStore::batchInsert<TrendSignal>(const std::vector<TrendSignal>&, const std::string&);
template bool SQLiteStore::batchInsert<SegmentProfile>(const std::vector<SegmentProfile>&, const std::string&);

} // namespace Persistence
} // namespace ConsumerAI
