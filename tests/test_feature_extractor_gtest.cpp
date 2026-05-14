#include <gtest/gtest.h>
#include <cmath>
#include <vector>
#include "preprocessing/FeatureExtractor.h"
#include "data_ingestion/DataIngestion.h"

using namespace ConsumerAI::Preprocessing;
using namespace ConsumerAI::DataIngestion;

class FeatureExtractorTest : public ::testing::Test {
protected:
    std::vector<ConsumerData> generateTestRecords(size_t count) {
        std::vector<ConsumerData> records;
        records.reserve(count);
        
        for (size_t i = 0; i < count; ++i) {
            ConsumerData data;
            data.consumerId = "CUST_" + std::to_string(i);
            data.region = (i % 4 == 0) ? "North" : (i % 4 == 1) ? "South" : (i % 4 == 2) ? "East" : "West";
            data.city = "City" + std::to_string(i % 10);
            data.age = 18 + (i % 50);
            data.gender = (i % 2 == 0) ? "male" : "female";
            data.income = 10000.0 + (i * 50.5);
            
            // Purchase history
            int numPurchases = 1 + (i % 10);
            for (int j = 0; j < numPurchases; ++j) {
                data.purchaseHistory.push_back("PROD_" + std::to_string(j % 5));
            }
            
            // Preferences
            data.preferences["category_food"] = 0.3 + (i % 10) * 0.07;
            data.preferences["category_personal_care"] = 0.2 + (i % 5) * 0.15;
            data.preferences["category_home_care"] = 0.1 + (i % 3) * 0.2;
            data.preferences["category_beverages"] = 0.25 + (i % 7) * 0.1;
            data.preferences["category_apparel"] = 0.15 + (i % 4) * 0.2;
            
            data.timestamp = "2024-01-" + std::string(1, '0' + (i % 2)) + std::to_string(1 + (i % 9));
            
            records.push_back(data);
        }
        
        return records;
    }
};

TEST_F(FeatureExtractorTest, MatrixDimensionsNRecords32Features) {
    FeatureExtractor extractor;
    
    // Generate exactly 50 test records
    size_t nRecords = 50;
    auto records = generateTestRecords(nRecords);
    
    auto matrix = extractor.extractFeatureMatrix(records);
    
    // Fatal check: must have exactly N rows
    ASSERT_EQ(matrix.size(), nRecords) 
        << "Feature matrix must have " << nRecords << " rows, got " << matrix.size();
    
    // Fatal check: each row must have exactly 32 columns
    for (size_t i = 0; i < matrix.size(); ++i) {
        ASSERT_EQ(matrix[i].size(), 32) 
            << "Row " << i << " must have exactly 32 features, got " << matrix[i].size();
    }
    
    // Soft check: verify non-empty matrix
    EXPECT_FALSE(matrix.empty());
    
    // Soft check: verify all rows have same number of columns
    for (size_t i = 1; i < matrix.size(); ++i) {
        EXPECT_EQ(matrix[i].size(), matrix[0].size())
            << "All rows must have consistent column count";
    }
}

TEST_F(FeatureExtractorTest, MatrixDimensionsWithZeroRecords) {
    FeatureExtractor extractor;
    
    std::vector<ConsumerData> emptyRecords;
    auto matrix = extractor.extractFeatureMatrix(emptyRecords);
    
    ASSERT_EQ(matrix.size(), 0) << "Empty input should produce 0-row matrix";
}

TEST_F(FeatureExtractorTest, MatrixDimensionsWithSingleRecord) {
    FeatureExtractor extractor;
    
    auto records = generateTestRecords(1);
    auto matrix = extractor.extractFeatureMatrix(records);
    
    ASSERT_EQ(matrix.size(), 1) << "Single record should produce 1-row matrix";
    ASSERT_EQ(matrix[0].size(), 32) << "Single record row must have 32 features";
}

TEST_F(FeatureExtractorTest, NoNaNValuesInMatrix) {
    FeatureExtractor extractor;
    
    auto records = generateTestRecords(100);
    auto matrix = extractor.extractFeatureMatrix(records);
    
    ASSERT_FALSE(matrix.empty()) << "Matrix should not be empty";
    
    // Check every single value for NaN
    for (size_t row = 0; row < matrix.size(); ++row) {
        for (size_t col = 0; col < matrix[row].size(); ++col) {
            bool isNan = std::isnan(matrix[row][col]);
            EXPECT_FALSE(isNan) 
                << "NaN detected at row " << row << ", col " << col;
            
            // Fatal check: fail immediately on NaN
            ASSERT_FALSE(isNan) 
                << "FATAL: NaN value found at [" << row << "][" << col << "]";
        }
    }
}

TEST_F(FeatureExtractorTest, NoInfiniteValuesInMatrix) {
    FeatureExtractor extractor;
    
    auto records = generateTestRecords(100);
    auto matrix = extractor.extractFeatureMatrix(records);
    
    ASSERT_FALSE(matrix.empty());
    
    for (size_t row = 0; row < matrix.size(); ++row) {
        for (size_t col = 0; col < matrix[row].size(); ++col) {
            EXPECT_TRUE(std::isfinite(matrix[row][col]))
                << "Infinite value detected at row " << row << ", col " << col;
            
            ASSERT_TRUE(std::isfinite(matrix[row][col]))
                << "FATAL: Infinite value found at [" << row << "][" << col << "]";
        }
    }
}

TEST_F(FeatureExtractorTest, FlatFeatureVectorExactly32Elements) {
    FeatureExtractor extractor;
    
    auto records = generateTestRecords(10);
    
    for (const auto& record : records) {
        auto flat = extractor.extractFlatFeaturesVector(record);
        
        ASSERT_EQ(flat.size(), 32) 
            << "Flat feature vector for " << record.consumerId 
            << " must have exactly 32 elements, got " << flat.size();
    }
}

TEST_F(FeatureExtractorTest, FeatureValueRangesValid) {
    FeatureExtractor extractor;
    
    auto records = generateTestRecords(50);
    auto matrix = extractor.extractFeatureMatrix(records);
    
    // Age feature (index 0) should match input age
    for (size_t i = 0; i < records.size(); ++i) {
        EXPECT_DOUBLE_EQ(matrix[i][0], static_cast<double>(records[i].age))
            << "Age feature mismatch at row " << i;
    }
    
    // Income feature (index 1) should match input income
    for (size_t i = 0; i < records.size(); ++i) {
        EXPECT_DOUBLE_EQ(matrix[i][1], records[i].income)
            << "Income feature mismatch at row " << i;
    }
    
    // Gender feature (index 2) should be 0.0, 0.5, or 1.0
    for (size_t i = 0; i < matrix.size(); ++i) {
        EXPECT_TRUE(matrix[i][2] == 0.0 || matrix[i][2] == 0.5 || matrix[i][2] == 1.0)
            << "Gender feature must be 0.0, 0.5, or 1.0 at row " << i;
    }
}

TEST_F(FeatureExtractorTest, EdgeCaseZeroIncome) {
    FeatureExtractor extractor;
    
    ConsumerData data;
    data.consumerId = "EDGE_001";
    data.age = 30;
    data.gender = "male";
    data.income = 0.0; // Edge case: zero income
    data.region = "North";
    data.city = "City0";
    data.timestamp = "2024-01-01";
    
    auto flat = extractor.extractFlatFeaturesVector(data);
    
    ASSERT_EQ(flat.size(), 32);
    
    // Income is 0, so log(income) should be 0 (not NaN)
    EXPECT_DOUBLE_EQ(flat[4], 0.0) << "Log of zero income should be 0.0, not NaN";
    EXPECT_DOUBLE_EQ(flat[6], 0.0) << "Sqrt of zero income should be 0.0";
    
    // Check no NaN values even with zero income
    for (size_t i = 0; i < flat.size(); ++i) {
        ASSERT_FALSE(std::isnan(flat[i])) 
            << "NaN found at index " << i << " with zero income";
    }
}

TEST_F(FeatureExtractorTest, EdgeCaseNegativeIncome) {
    FeatureExtractor extractor;
    
    ConsumerData data;
    data.consumerId = "EDGE_002";
    data.age = 25;
    data.gender = "female";
    data.income = -5000.0; // Edge case: negative income
    data.region = "South";
    data.city = "City1";
    data.timestamp = "2024-01-01";
    
    auto flat = extractor.extractFlatFeaturesVector(data);
    
    ASSERT_EQ(flat.size(), 32);
    
    // Log of negative should be handled gracefully (0.0 in our implementation)
    EXPECT_FALSE(std::isnan(flat[4])) << "Log of negative income should not be NaN";
    EXPECT_FALSE(std::isnan(flat[6])) << "Sqrt of negative income should not be NaN";
    
    // All values should be finite
    for (size_t i = 0; i < flat.size(); ++i) {
        ASSERT_TRUE(std::isfinite(flat[i])) 
            << "Non-finite value at index " << i << " with negative income";
    }
}

TEST_F(FeatureExtractorTest, EdgeCaseVeryLargeIncome) {
    FeatureExtractor extractor;
    
    ConsumerData data;
    data.consumerId = "EDGE_003";
    data.age = 40;
    data.gender = "male";
    data.income = 1e9; // Very large income
    data.region = "East";
    data.city = "City2";
    data.timestamp = "2024-01-01";
    
    auto flat = extractor.extractFlatFeaturesVector(data);
    
    ASSERT_EQ(flat.size(), 32);
    
    // All values should still be finite
    for (size_t i = 0; i < flat.size(); ++i) {
        ASSERT_TRUE(std::isfinite(flat[i])) 
            << "Non-finite value at index " << i << " with large income";
    }
}

TEST_F(FeatureExtractorTest, ConsistentOutputForSameInput) {
    FeatureExtractor extractor;
    
    ConsumerData data;
    data.consumerId = "CONSISTENT_001";
    data.age = 35;
    data.gender = "female";
    data.income = 50000.0;
    data.region = "West";
    data.city = "City3";
    data.purchaseHistory = {"PROD_A", "PROD_B", "PROD_C"};
    data.preferences["category_food"] = 0.8;
    data.timestamp = "2024-06-15";
    
    auto flat1 = extractor.extractFlatFeaturesVector(data);
    auto flat2 = extractor.extractFlatFeaturesVector(data);
    
    ASSERT_EQ(flat1.size(), 32);
    ASSERT_EQ(flat2.size(), 32);
    
    for (size_t i = 0; i < 32; ++i) {
        EXPECT_DOUBLE_EQ(flat1[i], flat2[i])
            << "Inconsistent value at index " << i << " for identical inputs";
    }
}

int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
