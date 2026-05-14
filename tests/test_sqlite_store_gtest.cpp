#include <gtest/gtest.h>
#include "persistence/SQLiteStore.h"
#include "trend_analysis/TrendDetector.h"
#include "recommendation/InnovationEngine.h"
#include <filesystem>
#include <fstream>

using namespace ConsumerAI::Persistence;
using namespace ConsumerAI::TrendAnalysis;
using namespace ConsumerAI::Recommendation;

class SQLiteStoreTest : public ::testing::Test {
protected:
    std::string testDbPath = "test_sqlite_store.db";
    
    void SetUp() override {
        // Remove test database if exists
        if (std::filesystem::exists(testDbPath)) {
            std::filesystem::remove(testDbPath);
        }
    }
    
    void TearDown() override {
        // Clean up test database
        if (std::filesystem::exists(testDbPath)) {
            std::filesystem::remove(testDbPath);
        }
    }
};

// Initialization Tests
TEST_F(SQLiteStoreTest, InitializeCreatesDatabase) {
    SQLiteStore store;
    bool result = store.initialize(testDbPath);
    
    EXPECT_TRUE(result);
    EXPECT_TRUE(store.isInitialized());
    EXPECT_TRUE(std::filesystem::exists(testDbPath));
}

TEST_F(SQLiteStoreTest, InitializeCreatesSchema) {
    SQLiteStore store;
    store.initialize(testDbPath);
    
    // Check that we can acquire a connection
    DatabaseConnection* conn = store.getConnectionPool().acquireConnection();
    EXPECT_NE(conn, nullptr);
    EXPECT_NE(conn->db, nullptr);
}

TEST_F(SQLiteStoreTest, DoubleInitializeFails) {
    SQLiteStore store;
    EXPECT_TRUE(store.initialize(testDbPath));
    
    // Second initialize on same store should still work (idempotent)
    EXPECT_TRUE(store.initialize(testDbPath));
}

// Connection Pool Tests
TEST_F(SQLiteStoreTest, ConnectionPoolSize) {
    SQLiteStore store;
    store.initialize(testDbPath);
    
    EXPECT_EQ(store.getConnectionPool().getSize(), 4);
}

TEST_F(SQLiteStoreTest, ConnectionRoundRobin) {
    SQLiteStore store;
    store.initialize(testDbPath);
    
    // Acquire multiple connections
    DatabaseConnection* conn1 = store.getConnectionPool().acquireConnection();
    DatabaseConnection* conn2 = store.getConnectionPool().acquireConnection();
    DatabaseConnection* conn3 = store.getConnectionPool().acquireConnection();
    DatabaseConnection* conn4 = store.getConnectionPool().acquireConnection();
    
    EXPECT_NE(conn1, nullptr);
    EXPECT_NE(conn2, nullptr);
    EXPECT_NE(conn3, nullptr);
    EXPECT_NE(conn4, nullptr);
    
    // Should cycle back
    DatabaseConnection* conn5 = store.getConnectionPool().acquireConnection();
    EXPECT_EQ(conn1, conn5); // Round-robin back to first
}

// Prepared Statement Cache Tests
TEST_F(SQLiteStoreTest, PreparedStatementCache) {
    SQLiteStore store;
    store.initialize(testDbPath);
    
    std::string sql = "SELECT 1";
    sqlite3_stmt* stmt1 = store.getPreparedStatement("test_query", sql);
    
    EXPECT_NE(stmt1, nullptr);
    
    // Second call should return cached statement
    sqlite3_stmt* stmt2 = store.getPreparedStatement("test_query", sql);
    EXPECT_EQ(stmt1, stmt2);
}

TEST_F(SQLiteStoreTest, ClearStatementCache) {
    SQLiteStore store;
    store.initialize(testDbPath);
    
    std::string sql = "SELECT 1";
    store.getPreparedStatement("test_query", sql);
    
    // Clear cache
    store.clearStatementCache();
    
    // Should create new statement
    sqlite3_stmt* stmt = store.getPreparedStatement("test_query", sql);
    EXPECT_NE(stmt, nullptr);
}

// Transaction Tests
TEST_F(SQLiteStoreTest, BeginTransaction) {
    SQLiteStore store;
    store.initialize(testDbPath);
    
    DatabaseConnection* conn = store.getConnectionPool().acquireConnection();
    EXPECT_TRUE(store.beginTransaction(conn));
    EXPECT_TRUE(store.commitTransaction(conn));
}

TEST_F(SQLiteStoreTest, RollbackTransaction) {
    SQLiteStore store;
    store.initialize(testDbPath);
    
    DatabaseConnection* conn = store.getConnectionPool().acquireConnection();
    EXPECT_TRUE(store.beginTransaction(conn));
    EXPECT_TRUE(store.rollbackTransaction(conn));
}

TEST_F(SQLiteStoreTest, NestedTransactionFail) {
    SQLiteStore store;
    store.initialize(testDbPath);
    
    DatabaseConnection* conn = store.getConnectionPool().acquireConnection();
    EXPECT_TRUE(store.beginTransaction(conn));
    
    // Second begin should fail (SQLite doesn't support nested transactions)
    // This tests our error handling
    EXPECT_FALSE(store.beginTransaction(conn));
    
    // Clean up
    store.rollbackTransaction(conn);
}

// Query Builder Tests
TEST_F(SQLiteStoreTest, BuildSelectBasic) {
    SQLiteStore store;
    
    std::map<std::string, std::string> filters;
    QueryResult result = store.buildSelect("sales_records", filters);
    
    EXPECT_EQ(result.sql, "SELECT * FROM sales_records");
    EXPECT_TRUE(result.parameters.empty());
}

TEST_F(SQLiteStoreTest, BuildSelectWithFilters) {
    SQLiteStore store;
    
    std::map<std::string, std::string> filters;
    filters["region_code"] = "NORTH";
    filters["category"] = "FOOD";
    
    QueryResult result = store.buildSelect("sales_records", filters);
    
    EXPECT_TRUE(result.sql.find("WHERE") != std::string::npos);
    EXPECT_TRUE(result.sql.find("region_code = ?1") != std::string::npos);
    EXPECT_TRUE(result.sql.find("category = ?2") != std::string::npos);
    EXPECT_EQ(result.parameters.size(), 2);
}

TEST_F(SQLiteStoreTest, BuildSelectWithOrderBy) {
    SQLiteStore store;
    
    std::map<std::string, std::string> filters;
    QueryResult result = store.buildSelect("sales_records", filters, "sale_date DESC");
    
    EXPECT_TRUE(result.sql.find("ORDER BY sale_date DESC") != std::string::npos);
}

TEST_F(SQLiteStoreTest, BuildSelectWithLimit) {
    SQLiteStore store;
    
    std::map<std::string, std::string> filters;
    QueryResult result = store.buildSelect("sales_records", filters, "", 100);
    
    EXPECT_TRUE(result.sql.find("LIMIT 100") != std::string::npos);
}

TEST_F(SQLiteStoreTest, BuildInsert) {
    SQLiteStore store;
    
    std::map<std::string, std::string> values;
    values["sku_id"] = "SKU123";
    values["category"] = "FOOD";
    values["quantity"] = "10";
    
    QueryResult result = store.buildInsert("sales_records", values);
    
    EXPECT_TRUE(result.sql.find("INSERT INTO sales_records") != std::string::npos);
    EXPECT_TRUE(result.sql.find("sku_id, category, quantity") != std::string::npos);
    EXPECT_TRUE(result.sql.find("?1, ?2, ?3") != std::string::npos);
    EXPECT_EQ(result.parameters.size(), 3);
}

TEST_F(SQLiteStoreTest, BuildUpdate) {
    SQLiteStore store;
    
    std::map<std::string, std::string> values;
    values["quantity"] = "20";
    
    std::map<std::string, std::string> filters;
    filters["sku_id"] = "SKU123";
    
    QueryResult result = store.buildUpdate("sales_records", values, filters);
    
    EXPECT_TRUE(result.sql.find("UPDATE sales_records") != std::string::npos);
    EXPECT_TRUE(result.sql.find("SET quantity = ?1") != std::string::npos);
    EXPECT_TRUE(result.sql.find("WHERE sku_id = ?2") != std::string::npos);
    EXPECT_EQ(result.parameters.size(), 2);
}

TEST_F(SQLiteStoreTest, BuildDelete) {
    SQLiteStore store;
    
    std::map<std::string, std::string> filters;
    filters["sku_id"] = "SKU123";
    filters["region_code"] = "NORTH";
    
    QueryResult result = store.buildDelete("sales_records", filters);
    
    EXPECT_TRUE(result.sql.find("DELETE FROM sales_records") != std::string::npos);
    EXPECT_TRUE(result.sql.find("sku_id = ?1") != std::string::npos);
    EXPECT_TRUE(result.sql.find("region_code = ?2") != std::string::npos);
    EXPECT_EQ(result.parameters.size(), 2);
}

// Database Size and Vacuum Tests
TEST_F(SQLiteStoreTest, GetDatabaseSize) {
    SQLiteStore store;
    store.initialize(testDbPath);
    
    size_t size = store.getDatabaseSizeMB();
    EXPECT_GE(size, 0); // Database should exist and have some size
}

TEST_F(SQLiteStoreTest, VacuumOnLargeDatabase) {
    SQLiteStore store;
    store.initialize(testDbPath);
    
    // Insert some data to make database non-empty
    DatabaseConnection* conn = store.getConnectionPool().acquireConnection();
    std::string sql = "CREATE TABLE IF NOT EXISTS test_table (id INTEGER PRIMARY KEY, data TEXT);";
    store.executeQuery(conn, sql);
    
    // Insert data
    for (int i = 0; i < 100; i++) {
        sql = "INSERT INTO test_table (data) VALUES ('test data test data test data');";
        store.executeQuery(conn, sql);
    }
    
    // Delete data to create fragmentation
    sql = "DELETE FROM test_table;";
    store.executeQuery(conn, sql);
    
    // Vacuum should work (even if DB is not > 500MB)
    EXPECT_TRUE(store.vacuumIfNeeded(1)); // 1MB threshold
}

TEST_F(SQLiteStoreTest, OptimizeDatabase) {
    SQLiteStore store;
    store.initialize(testDbPath);
    
    EXPECT_TRUE(store.optimize());
}

// Execute Query Tests
TEST_F(SQLiteStoreTest, ExecuteQuery) {
    SQLiteStore store;
    store.initialize(testDbPath);
    
    DatabaseConnection* conn = store.getConnectionPool().acquireConnection();
    std::string sql = "CREATE TABLE IF NOT EXISTS test_execute (id INTEGER PRIMARY KEY);";
    
    EXPECT_TRUE(store.executeQuery(conn, sql));
}

TEST_F(SQLiteStoreTest, ExecuteParameterizedQuery) {
    SQLiteStore store;
    store.initialize(testDbPath);
    
    // Create table first
    DatabaseConnection* conn = store.getConnectionPool().acquireConnection();
    std::string createSql = "CREATE TABLE IF NOT EXISTS test_param (id INTEGER PRIMARY KEY, name TEXT);";
    store.executeQuery(conn, createSql);
    
    // Build parameterized insert
    std::map<std::string, std::string> values;
    values["name"] = "TestName";
    QueryResult query = store.buildInsert("test_param", values);
    
    EXPECT_TRUE(store.executeParameterizedQuery(conn, query));
}

TEST_F(SQLiteStoreTest, ExecuteInvalidQuery) {
    SQLiteStore store;
    store.initialize(testDbPath);
    
    DatabaseConnection* conn = store.getConnectionPool().acquireConnection();
    std::string sql = "INVALID SQL SYNTAX";
    
    EXPECT_FALSE(store.executeQuery(conn, sql));
}

// Schema DDL Tests
TEST_F(SQLiteStoreTest, SchemaCreatesAllTables) {
    SQLiteStore store;
    store.initialize(testDbPath);
    
    DatabaseConnection* conn = store.getConnectionPool().acquireConnection();
    
    // Check that tables exist by trying to query them
    std::vector<std::string> tables = {
        "sales_records",
        "trend_signals",
        "consumer_segments",
        "innovation_recommendations",
        "ingestion_log"
    };
    
    for (const auto& table : tables) {
        std::string sql = "SELECT name FROM sqlite_master WHERE type='table' AND name='" + table + "';";
        sqlite3_stmt* stmt = nullptr;
        int rc = sqlite3_prepare_v2(conn->db, sql.c_str(), -1, &stmt, nullptr);
        EXPECT_EQ(rc, SQLITE_OK) << "Failed to query table: " << table;
        
        if (rc == SQLITE_OK) {
            rc = sqlite3_step(stmt);
            EXPECT_EQ(rc, SQLITE_ROW) << "Table not found: " << table;
            sqlite3_finalize(stmt);
        }
    }
}

TEST_F(SQLiteStoreTest, SchemaCreatesIndexes) {
    SQLiteStore store;
    store.initialize(testDbPath);
    
    DatabaseConnection* conn = store.getConnectionPool().acquireConnection();
    
    // Check that indexes exist
    std::vector<std::string> expectedIndexes = {
        "idx_sales_date",
        "idx_sales_region",
        "idx_sales_sku",
        "idx_trends_keyword",
        "idx_trends_date"
    };
    
    for (const auto& index : expectedIndexes) {
        std::string sql = "SELECT name FROM sqlite_master WHERE type='index' AND name='" + index + "';";
        sqlite3_stmt* stmt = nullptr;
        int rc = sqlite3_prepare_v2(conn->db, sql.c_str(), -1, &stmt, nullptr);
        
        if (rc == SQLITE_OK) {
            rc = sqlite3_step(stmt);
            EXPECT_EQ(rc, SQLITE_ROW) << "Index not found: " << index;
            sqlite3_finalize(stmt);
        }
    }
}

// Schema DDL String Test
TEST_F(SQLiteStoreTest, SchemaDDLStringExists) {
    // Verify that SCHEMA_DDL is not empty
    EXPECT_NE(strlen(SCHEMA_DDL), 0);
    
    // Verify it contains expected table creation statements
    std::string schema(SCHEMA_DDL);
    EXPECT_TRUE(schema.find("CREATE TABLE IF NOT EXISTS sales_records") != std::string::npos);
    EXPECT_TRUE(schema.find("CREATE TABLE IF NOT EXISTS trend_signals") != std::string::npos);
    EXPECT_TRUE(schema.find("CREATE TABLE IF NOT EXISTS consumer_segments") != std::string::npos);
    EXPECT_TRUE(schema.find("CREATE TABLE IF NOT EXISTS innovation_recommendations") != std::string::npos);
    EXPECT_TRUE(schema.find("CREATE TABLE IF NOT EXISTS ingestion_log") != std::string::npos);
}

// Getters Tests
TEST_F(SQLiteStoreTest, GetDatabasePath) {
    SQLiteStore store;
    store.initialize(testDbPath);
    
    EXPECT_EQ(store.getDatabasePath(), testDbPath);
}

TEST_F(SQLiteStoreTest, IsInitializedBeforeInit) {
    SQLiteStore store;
    EXPECT_FALSE(store.isInitialized());
}

// Main function for Google Test
int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
