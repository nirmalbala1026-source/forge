/**
 * @file example_sales_feature_extraction.cpp
 * @brief Example demonstrating how to use SalesFeatureExtractor
 */

#include "preprocessing/SalesFeatureExtractor.h"
#include "utils/Logger.h"
#include <iostream>
#include <iomanip>

using namespace ConsumerAI::Preprocessing;

/**
 * @brief Example: Extract features from sales records
 */
void exampleSalesFeatureExtraction() {
    LOG_INFO("========== Sales Feature Extraction Example ==========");

    // Step 1: Prepare sample sales records
    std::vector<fmcg::SalesRecord> records = {
        {"SKU001", "2024-06-15", 100.0, 5000.0, 50.0, "Maharashtra", "online"},
        {"SKU002", "2024-06-16", 150.0, 7500.0, 50.0, "Karnataka", "retail"},
        {"SKU001", "2024-06-22", 120.0, 6000.0, 50.0, "Maharashtra", "online"},
        {"SKU003", "2024-06-17", 80.0, 4000.0, 50.0, "Tamil Nadu", "retail"},
        {"SKU002", "2024-07-01", 110.0, 5500.0, 50.0, "Karnataka", "online"},
    };

    // Step 2: Load India context (festivals, climate zones, tiers, regions)
    fmcg::IndiaContextLoader contextLoader;
    try {
        contextLoader.load_all("fmcg_intel/data");  // Adjust path as needed
    } catch (const std::exception& e) {
        LOG_WARN("Could not load context data: " + std::string(e.what()));
        LOG_INFO("Continuing with default context...");
    }

    // Step 3: Create feature extractor and extract features
    SalesFeatureExtractor extractor;
    SalesFeatureMatrix featureMatrix = extractor.extractFeatures(records, contextLoader);

    // Step 4: Display results
    std::cout << "\n=== FEATURE EXTRACTION RESULTS ===\n";
    std::cout << "Records: " << featureMatrix.numRecords() << "\n";
    std::cout << "Features: " << featureMatrix.numFeatures() << "\n\n";

    // Display feature names
    std::cout << "Feature Names:\n";
    for (size_t i = 0; i < featureMatrix.featureNames.size(); ++i) {
        std::cout << "  [" << std::setw(2) << i << "] " << featureMatrix.featureNames[i] << "\n";
    }

    // Display feature matrix
    std::cout << "\nFeature Matrix (first 5 features):\n";
    const auto& matrix = featureMatrix.matrix;
    for (size_t i = 0; i < matrix.rows(); ++i) {
        std::cout << "Record " << i << ": ";
        for (size_t j = 0; j < std::min((size_t)5, (size_t)matrix.cols()); ++j) {
            std::cout << std::fixed << std::setprecision(2) << matrix(i, j) << ", ";
        }
        std::cout << "...\n";
    }

    // Query specific feature indices
    std::cout << "\nFeature Index Lookups:\n";
    std::cout << "  log1p_units_sold index: " << extractor.getFeatureIndex("log1p_units_sold") << "\n";
    std::cout << "  day_of_week index: " << extractor.getFeatureIndex("day_of_week") << "\n";
    std::cout << "  is_weekend index: " << extractor.getFeatureIndex("is_weekend") << "\n";
    std::cout << "  festival_proximity index: " << extractor.getFeatureIndex("festival_proximity") << "\n";
    std::cout << "  tier_tier1 index: " << extractor.getFeatureIndex("tier_tier1") << "\n";

    LOG_INFO("Feature extraction example completed successfully");
}

/**
 * @brief Example: Access specific features from the matrix
 */
void exampleAccessingSpecificFeatures(const SalesFeatureMatrix& featureMatrix) {
    LOG_INFO("Accessing specific features...");

    // Get the log1p units sold for each record
    int logUnitsIdx = featureMatrix.featureIndices.at("log1p_units_sold");
    int dayOfWeekIdx = featureMatrix.featureIndices.at("day_of_week");
    int isWeekendIdx = featureMatrix.featureIndices.at("is_weekend");

    std::cout << "\nLog Units vs Day of Week vs Is Weekend:\n";
    for (size_t i = 0; i < featureMatrix.matrix.rows(); ++i) {
        std::cout << "Record " << i << ": ";
        std::cout << "logUnits=" << std::fixed << std::setprecision(2) 
                  << featureMatrix.matrix(i, logUnitsIdx) << ", ";
        std::cout << "dayOfWeek=" << static_cast<int>(featureMatrix.matrix(i, dayOfWeekIdx)) << ", ";
        std::cout << "isWeekend=" << static_cast<int>(featureMatrix.matrix(i, isWeekendIdx)) << "\n";
    }
}

/**
 * @brief Example: Use extracted features for ML model training
 */
void exampleMachineLearningWorkflow(const SalesFeatureMatrix& featureMatrix) {
    LOG_INFO("Demonstrating ML workflow...");

    // The feature matrix can be directly used with Eigen-based ML libraries
    const Eigen::MatrixXd& X = featureMatrix.matrix;
    
    std::cout << "\nFeature matrix ready for ML:\n";
    std::cout << "  Dimensions: " << X.rows() << " x " << X.cols() << "\n";
    std::cout << "  Type: Eigen::MatrixXd\n";
    std::cout << "  Can be used directly with:\n";
    std::cout << "    - Neural networks (Eigen-based)\n";
    std::cout << "    - Linear/logistic regression\n";
    std::cout << "    - Random forests\n";
    std::cout << "    - SVM and other sklearn-compatible libraries\n";

    // Example: Compute column statistics
    std::cout << "\nFeature Statistics:\n";
    for (size_t col = 0; col < std::min((size_t)5, (size_t)X.cols()); ++col) {
        Eigen::VectorXd colVec = X.col(col);
        double mean = colVec.mean();
        double stdDev = std::sqrt(((colVec.array() - mean).square()).mean());
        
        std::cout << "  [" << featureMatrix.featureNames[col] << "] "
                  << "mean=" << std::fixed << std::setprecision(3) << mean 
                  << ", std=" << stdDev << "\n";
    }
}

int main() {
    try {
        // Run examples
        exampleSalesFeatureExtraction();
        
        LOG_INFO("Examples completed successfully!");
        return 0;
    } catch (const std::exception& e) {
        LOG_ERROR(std::string("Exception in example: ") + e.what());
        return 1;
    }
}
