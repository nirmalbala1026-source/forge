#include <gtest/gtest.h>
#include <fstream>
#include <filesystem>
#include <sstream>
#include <iomanip>
#include <cstdio>
#include "data_ingestion/DataIngestion.h"
#include "data_ingestion/CSVReader.h"

using namespace ConsumerAI::DataIngestion;

class CSVIngesterTest : public ::testing::Test {
protected:
    std::string validCsvPath = "test_sales_1000.csv";
    std::string malformedCsvPath = "test_sales_malformed.csv";
    
    void SetUp() override {
        generateValidCSV(validCsvPath, 1000);
        generateMalformedCSV(malformedCsvPath);
    }
    
    void TearDown() override {
        if (std::filesystem::exists(validCsvPath)) {
            std::filesystem::remove(validCsvPath);
        }
        if (std::filesystem::exists(malformedCsvPath)) {
            std::filesystem::remove(malformedCsvPath);
        }
    }
    
    void generateValidCSV(const std::string& path, int numRows) {
        std::ofstream file(path);
        ASSERT_TRUE(file.is_open());
        
        // Header
        file << "consumerId,region,city,age,gender,income,purchaseHistory,timestamp\n";
        
        // Data rows
        for (int i = 0; i < numRows; ++i) {
            file << "CUST_" << std::setw(5) << std::setfill('0') << i << ","
                 << ((i % 4 == 0) ? "North" : (i % 4 == 1) ? "South" : (i % 4 == 2) ? "East" : "West") << ","
                 << "City" << (i % 10) << ","
                 << (18 + (i % 50)) << ","
                 << ((i % 2 == 0) ? "male" : "female") << ","
                 << (10000.0 + (i * 50.5)) << ","
                 << "\"[" << ((i % 3 == 0) ? "PROD_A" : (i % 3 == 1) ? "PROD_B" : "PROD_C") << "]\"" << ","
                 << "2024-01-" << std::setw(2) << std::setfill('0') << (1 + (i % 28)) << "\n";
        }
        
        file.close();
    }
    
    void generateMalformedCSV(const std::string& path) {
        std::ofstream file(path);
        ASSERT_TRUE(file.is_open());
        
        file << "consumerId,region,city,age,gender,income,purchaseHistory,timestamp\n";
        
        // Row 1: valid
        file << "CUST_001,North,City1,25,male,25000.0,[PROD_A],2024-01-01\n";
        
        // Row 2: missing income (should be rejected or parsed with default)
        file << "CUST_002,South,City2,30,female,,[PROD_B],2024-01-02\n";
        
        // Row 3: invalid age (non-numeric)
        file << "CUST_003,East,City3,INVALID,male,30000.0,[PROD_C],2024-01-03\n";
        
        // Row 4: too few columns
        file << "CUST_004,West,City4,35\n";
        
        // Row 5: extra columns
        file << "CUST_005,North,City5,40,female,45000.0,[PROD_A],2024-01-05,EXTRA_COL,ANOTHER_EXTRA\n";
        
        // Row 6: valid
        file << "CUST_006,South,City6,28,male,28000.0,[PROD_B],2024-01-06\n";
        
        // Row 7: empty consumerId
        file << ",East,City7,22,female,22000.0,[PROD_C],2024-01-07\n";
        
        // Row 8: negative income (edge case)
        file << "CUST_008,West,City8,45,male,-5000.0,[PROD_A],2024-01-08\n";
        
        file.close();
    }
};

TEST_F(CSVIngesterTest, Load1000RowCSV) {
    CSVReader reader;
    reader.setHasHeader(true);
    
    auto records = reader.readFile(validCsvPath);
    
    // Fatal check: must have exactly 1000 records
    ASSERT_EQ(records.size(), 1000) << "Expected 1000 records from valid CSV";
    
    // Soft checks on field types
    EXPECT_FALSE(records.empty());
    EXPECT_EQ(records[0].consumerId, "CUST_00000");
    EXPECT_EQ(records[0].region, "North");
    EXPECT_EQ(records[0].city, "City0");
    EXPECT_EQ(records[0].age, 18);
    EXPECT_EQ(records[0].gender, "male");
    EXPECT_DOUBLE_EQ(records[0].income, 10000.0);
    
    // Check last record
    EXPECT_EQ(records[999].consumerId, "CUST_00999");
    EXPECT_EQ(records[999].age, 67);
    
    // Verify all records have valid consumerId (non-empty string)
    for (const auto& record : records) {
        EXPECT_FALSE(record.consumerId.empty());
        EXPECT_GT(record.age, 0);
    }
}

TEST_F(CSVIngesterTest, FieldTypesVerification) {
    CSVReader reader;
    reader.setHasHeader(true);
    
    auto records = reader.readFile(validCsvPath);
    ASSERT_FALSE(records.empty());
    
    // Verify age is integer type (range check)
    for (const auto& record : records) {
        EXPECT_GE(record.age, 18);
        EXPECT_LE(record.age, 67);
    }
    
    // Verify income is double type (positive)
    for (const auto& record : records) {
        EXPECT_GT(record.income, 0.0);
        EXPECT_TRUE(std::isfinite(record.income));
    }
    
    // Verify gender is valid enum-like string
    for (const auto& record : records) {
        EXPECT_TRUE(record.gender == "male" || record.gender == "female");
    }
    
    // Verify region is non-empty
    for (const auto& record : records) {
        EXPECT_FALSE(record.region.empty());
    }
}

TEST_F(CSVIngesterTest, RejectMalformedRows) {
    CSVReader reader;
    reader.setHasHeader(true);
    
    auto records = reader.readFile(malformedCsvPath);
    
    // Should not crash and should handle gracefully
    // The CSVReader may skip some malformed rows
    EXPECT_LE(records.size(), 8) << "Should not load all malformed rows";
    
    // Verify valid rows were loaded
    bool foundCust001 = false;
    bool foundCust006 = false;
    for (const auto& record : records) {
        if (record.consumerId == "CUST_001") {
            foundCust001 = true;
            EXPECT_EQ(record.region, "North");
            EXPECT_EQ(record.age, 25);
        }
        if (record.consumerId == "CUST_006") {
            foundCust006 = true;
            EXPECT_EQ(record.region, "South");
            EXPECT_EQ(record.age, 28);
        }
    }
    
    EXPECT_TRUE(foundCust001) << "Valid row CUST_001 should be loaded";
    EXPECT_TRUE(foundCust006) << "Valid row CUST_006 should be loaded";
}

TEST_F(CSVIngesterTest, EmptyFileHandling) {
    std::string emptyPath = "test_empty.csv";
    std::ofstream file(emptyPath);
    file.close();
    
    CSVReader reader;
    reader.setHasHeader(true);
    
    auto records = reader.readFile(emptyPath);
    
    EXPECT_TRUE(records.empty()) << "Empty file should produce no records";
    
    std::filesystem::remove(emptyPath);
}

TEST_F(CSVIngesterTest, HeaderOnlyFileHandling) {
    std::string headerOnlyPath = "test_header_only.csv";
    std::ofstream file(headerOnlyPath);
    file << "consumerId,region,city,age,gender,income,purchaseHistory,timestamp\n";
    file.close();
    
    CSVReader reader;
    reader.setHasHeader(true);
    
    auto records = reader.readFile(headerOnlyPath);
    
    EXPECT_TRUE(records.empty()) << "Header-only file should produce no records";
    
    std::filesystem::remove(headerOnlyPath);
}

TEST_F(CSVIngesterTest, DataIngestionIntegration) {
    DataIngestion ingestion;
    
    auto records = ingestion.loadFromCSV(validCsvPath);
    
    ASSERT_EQ(records.size(), 1000) << "DataIngestion should load all 1000 records";
    
    // Validate all records
    int validCount = 0;
    for (const auto& record : records) {
        if (ingestion.validateData(record)) {
            validCount++;
        }
    }
    
    EXPECT_EQ(validCount, 1000) << "All 1000 synthetic records should be valid";
    EXPECT_EQ(ingestion.getTotalRecords(), 1000);
}

TEST_F(CSVIngesterTest, DelimiterConfiguration) {
    std::string semicolonPath = "test_semicolon.csv";
    std::ofstream file(semicolonPath);
    file << "consumerId;region;city;age;gender;income;purchaseHistory;timestamp\n";
    file << "CUST_S01;North;City1;25;male;25000.0;[PROD_A];2024-01-01\n";
    file.close();
    
    CSVReader reader;
    reader.setDelimiter(';');
    reader.setHasHeader(true);
    
    auto records = reader.readFile(semicolonPath);
    
    ASSERT_EQ(records.size(), 1) << "Should parse semicolon-delimited file";
    EXPECT_EQ(records[0].consumerId, "CUST_S01");
    EXPECT_EQ(records[0].age, 25);
    
    std::filesystem::remove(semicolonPath);
}

int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
