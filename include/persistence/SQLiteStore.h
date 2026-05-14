#pragma once

#include <string>
#include <vector>
#include <map>
#include <memory>
#include <mutex>
#include <atomic>
#include <sqlite3.h>

namespace ConsumerAI {
namespace Persistence {

// Schema DDL as string constant
constexpr const char* SCHEMA_DDL = R"(
-- Sales Records Table
CREATE TABLE IF NOT EXISTS sales_records (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    sku_id TEXT NOT NULL,
    product_name TEXT,
    category TEXT NOT NULL,
    region_code TEXT NOT NULL,
    state TEXT NOT NULL,
    city TEXT,
    sale_date DATE NOT NULL,
    quantity INTEGER NOT NULL,
    unit_price REAL NOT NULL,
    total_amount REAL NOT NULL,
    consumer_id TEXT,
    segment_id TEXT,
    channel TEXT,
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    updated_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
);

CREATE INDEX IF NOT EXISTS idx_sales_date ON sales_records(sale_date);
CREATE INDEX IF NOT EXISTS idx_sales_region ON sales_records(region_code);
CREATE INDEX IF NOT EXISTS idx_sales_sku ON sales_records(sku_id);
CREATE INDEX IF NOT EXISTS idx_sales_category ON sales_records(category);
CREATE INDEX IF NOT EXISTS idx_sales_segment ON sales_records(segment_id);
CREATE INDEX IF NOT EXISTS idx_sales_composite ON sales_records(sale_date, region_code, sku_id);

-- Trend Signals Table
CREATE TABLE IF NOT EXISTS trend_signals (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    keyword TEXT NOT NULL,
    growth_rate REAL NOT NULL,
    spike_detected INTEGER NOT NULL DEFAULT 0,
    affected_states TEXT,
    first_detected_date DATE,
    confidence_score REAL NOT NULL,
    trend_type TEXT NOT NULL,
    last_updated TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    UNIQUE(keyword, trend_type)
);

CREATE INDEX IF NOT EXISTS idx_trends_keyword ON trend_signals(keyword);
CREATE INDEX IF NOT EXISTS idx_trends_date ON trend_signals(first_detected_date);
CREATE INDEX IF NOT EXISTS idx_trends_type ON trend_signals(trend_type);
CREATE INDEX IF NOT EXISTS idx_trends_confidence ON trend_signals(confidence_score);
CREATE INDEX IF NOT EXISTS idx_trends_updated ON trend_signals(last_updated);

-- Consumer Segments Table
CREATE TABLE IF NOT EXISTS consumer_segments (
    segment_id TEXT PRIMARY KEY,
    segment_name TEXT NOT NULL,
    segment_size REAL NOT NULL,
    demographic_profile TEXT,
    preferred_categories TEXT,
    avg_spending_power REAL,
    target_states TEXT,
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    updated_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
);

CREATE INDEX IF NOT EXISTS idx_segments_size ON consumer_segments(segment_size);
CREATE INDEX IF NOT EXISTS idx_segments_spending ON consumer_segments(avg_spending_power);

-- Innovation Recommendations Table
CREATE TABLE IF NOT EXISTS innovation_recommendations (
    idea_id TEXT PRIMARY KEY,
    target_segment_id TEXT NOT NULL,
    suggested_category TEXT NOT NULL,
    key_ingredient_trend TEXT NOT NULL,
    price_tier TEXT NOT NULL,
    suggested_mrp_min REAL NOT NULL,
    suggested_mrp_max REAL NOT NULL,
    target_states TEXT,
    rationale_text TEXT,
    score REAL NOT NULL,
    trend_growth_score REAL NOT NULL,
    segment_size_score REAL NOT NULL,
    gap_magnitude_score REAL NOT NULL,
    margin_estimate_score REAL NOT NULL,
    created_timestamp TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    trend_source TEXT
);

CREATE INDEX IF NOT EXISTS idx_innovation_segment ON innovation_recommendations(target_segment_id);
CREATE INDEX IF NOT EXISTS idx_innovation_category ON innovation_recommendations(suggested_category);
CREATE INDEX IF NOT EXISTS idx_innovation_price ON innovation_recommendations(price_tier);
CREATE INDEX IF NOT EXISTS idx_innovation_score ON innovation_recommendations(score);
CREATE INDEX IF NOT EXISTS idx_innovation_created ON innovation_recommendations(created_timestamp);

-- Ingestion Log Table
CREATE TABLE IF NOT EXISTS ingestion_log (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    source_type TEXT NOT NULL,
    source_path TEXT,
    records_processed INTEGER NOT NULL,
    records_failed INTEGER NOT NULL DEFAULT 0,
    file_size_bytes INTEGER,
    checksum TEXT,
    status TEXT NOT NULL,
    error_message TEXT,
    started_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    completed_at TIMESTAMP,
    duration_ms INTEGER
);

CREATE INDEX IF NOT EXISTS idx_ingestion_status ON ingestion_log(status);
CREATE INDEX IF NOT EXISTS idx_ingestion_started ON ingestion_log(started_at);
CREATE INDEX IF NOT EXISTS idx_ingestion_type ON ingestion_log(source_type);
)";

// Database connection wrapper
struct DatabaseConnection {
    sqlite3* db;
    std::mutex mtx;
    std::map<std::string, sqlite3_stmt*> statementCache;
    
    DatabaseConnection() : db(nullptr) {}
    ~DatabaseConnection() {
        // Clear statement cache
        for (auto& [key, stmt] : statementCache) {
            if (stmt) sqlite3_finalize(stmt);
        }
        if (db) sqlite3_close(db);
    }
};

// Query builder result
struct QueryResult {
    std::string sql;
    std::vector<std::pair<std::string, std::string>> parameters; // name, value
    
    QueryResult() = default;
    QueryResult(const std::string& s) : sql(s) {}
};

// Connection pool
class ConnectionPool {
public:
    ConnectionPool(int size = 4);
    ~ConnectionPool();
    
    bool initialize(const std::string& dbPath);
    DatabaseConnection* acquireConnection();
    void releaseConnection(DatabaseConnection* conn);
    void closeAll();
    
    int getSize() const { return poolSize_; }
    
private:
    int poolSize_;
    std::vector<std::unique_ptr<DatabaseConnection>> connections_;
    std::atomic<int> roundRobinIndex_{0};
    std::mutex poolMutex_;
};

// Main SQLiteStore class
class SQLiteStore {
public:
    SQLiteStore();
    ~SQLiteStore();
    
    // Initialization
    bool initialize(const std::string& dbPath);
    bool initializeSchema();
    
    // Connection pool
    ConnectionPool& getConnectionPool() { return connectionPool_; }
    
    // Prepared statement cache
    sqlite3_stmt* getPreparedStatement(const std::string& queryName, const std::string& sql);
    void clearStatementCache();
    
    // Transactions
    bool beginTransaction(DatabaseConnection* conn);
    bool commitTransaction(DatabaseConnection* conn);
    bool rollbackTransaction(DatabaseConnection* conn);
    
    template<typename T>
    bool batchInsert(const std::vector<T>& items, const std::string& tableName);
    
    // Query builder (parameterized, no string concat)
    QueryResult buildSelect(const std::string& table,
                           const std::map<std::string, std::string>& filters,
                           const std::string& orderBy = "",
                           int limit = 0);
    
    QueryResult buildInsert(const std::string& table,
                           const std::map<std::string, std::string>& values);
    
    QueryResult buildUpdate(const std::string& table,
                           const std::map<std::string, std::string>& values,
                           const std::map<std::string, std::string>& filters);
    
    QueryResult buildDelete(const std::string& table,
                           const std::map<std::string, std::string>& filters);
    
    // Execution
    bool executeQuery(DatabaseConnection* conn, const std::string& sql);
    bool executeParameterizedQuery(DatabaseConnection* conn, const QueryResult& query);
    
    // Utility
    bool vacuumIfNeeded(size_t thresholdMB = 500);
    size_t getDatabaseSizeMB();
    bool optimize();
    
    // Getters
    std::string getDatabasePath() const { return dbPath_; }
    bool isInitialized() const { return initialized_; }
    
private:
    std::string dbPath_;
    ConnectionPool connectionPool_;
    bool initialized_;
    
    // Helper methods
    bool checkAndVacuum(size_t thresholdMB);
    std::string generatePlaceholder(int index);
    bool bindParameters(sqlite3_stmt* stmt, const std::vector<std::pair<std::string, std::string>>& params);
};

} // namespace Persistence
} // namespace ConsumerAI
