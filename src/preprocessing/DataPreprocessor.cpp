#include "preprocessing/DataPreprocessor.h"
#include "utils/Logger.h"
#include <algorithm>
#include <numeric>

namespace ConsumerAI {
namespace Preprocessing {

DataPreprocessor::DataPreprocessor() 
    : normalizationMethod_("minmax"), enableFeatureScaling_(true) {
    LOG_INFO("DataPreprocessor initialized");
}

DataPreprocessor::~DataPreprocessor() {
    LOG_INFO("DataPreprocessor destroyed");
}

std::vector<ProcessedData> DataPreprocessor::process(
    const std::vector<ConsumerData>& rawData) {
    
    LOG_INFO("Processing " + std::to_string(rawData.size()) + " consumer records");
    
    std::vector<ProcessedData> processedData;
    
    for (const auto& consumer : rawData) {
        ProcessedData processed;
        processed.consumerId = consumer.consumerId;
        processed.region = consumer.region;
        processed.normalizedIncome = consumer.income;
        processed.ageGroup = calculateAgeGroup(consumer.age);
        processed.features = extractFeatures(consumer);
        
        processedData.push_back(processed);
    }
    
    // Apply preprocessing pipeline
    processedData = handleMissingValues(processedData);
    processedData = encodeCategorical(processedData);
    
    if (enableFeatureScaling_) {
        processedData = normalizeFeatures(processedData);
    }
    
    LOG_INFO("Processing complete, " + std::to_string(processedData.size()) + " records");
    return processedData;
}

std::vector<ProcessedData> DataPreprocessor::normalizeFeatures(
    const std::vector<ProcessedData>& data) {
    
    LOG_INFO("Normalizing features");
    
    if (data.empty()) return data;
    
    // Calculate min/max for each feature
    size_t numFeatures = data[0].features.size();
    std::vector<double> minValues(numFeatures, std::numeric_limits<double>::max());
    std::vector<double> maxValues(numFeatures, std::numeric_limits<double>::lowest());
    
    for (const auto& record : data) {
        for (size_t i = 0; i < record.features.size(); ++i) {
            minValues[i] = std::min(minValues[i], record.features[i]);
            maxValues[i] = std::max(maxValues[i], record.features[i]);
        }
    }
    
    // Normalize
    std::vector<ProcessedData> normalizedData = data;
    for (auto& record : normalizedData) {
        for (size_t i = 0; i < record.features.size(); ++i) {
            if (normalizationMethod_ == "minmax") {
                record.features[i] = minMaxNormalize(
                    record.features[i], minValues[i], maxValues[i]);
            } else if (normalizationMethod_ == "zscore") {
                // Calculate mean and std dev for z-score
                double mean = 0.0;
                for (const auto& r : data) mean += r.features[i];
                mean /= data.size();
                
                double variance = 0.0;
                for (const auto& r : data) {
                    variance += (r.features[i] - mean) * (r.features[i] - mean);
                }
                variance /= data.size();
                double stdDev = std::sqrt(variance);
                
                record.features[i] = zScoreNormalize(record.features[i], mean, stdDev);
            }
        }
    }
    
    LOG_INFO("Feature normalization complete");
    return normalizedData;
}

std::vector<ProcessedData> DataPreprocessor::encodeCategorical(
    const std::vector<ProcessedData>& data) {
    
    LOG_INFO("Encoding categorical variables");
    
    // Build encoding maps
    std::map<std::string, int> regionEncoding;
    int regionCode = 0;
    for (const auto& record : data) {
        if (regionEncoding.find(record.region) == regionEncoding.end()) {
            regionEncoding[record.region] = regionCode++;
        }
    }
    
    // Apply encoding
    std::vector<ProcessedData> encodedData = data;
    for (auto& record : encodedData) {
        record.category = std::to_string(regionEncoding[record.region]);
    }
    
    categoricalEncoding_ = regionEncoding;
    LOG_INFO("Categorical encoding complete");
    return encodedData;
}

std::vector<ProcessedData> DataPreprocessor::handleMissingValues(
    const std::vector<ProcessedData>& data) {
    
    LOG_INFO("Handling missing values");
    
    std::vector<ProcessedData> cleanedData = data;
    
    for (auto& record : cleanedData) {
        // Fill missing features with median
        for (auto& feature : record.features) {
            if (std::isnan(feature) || feature == 0.0) {
                feature = 0.0; // Simple imputation
            }
        }
    }
    
    LOG_INFO("Missing value handling complete");
    return cleanedData;
}

std::vector<double> DataPreprocessor::extractFeatures(const ConsumerData& data) {
    std::vector<double> features;
    
    // Demographic features
    features.push_back(static_cast<double>(data.age));
    features.push_back(data.income);
    features.push_back(data.gender == "male" ? 1.0 : 0.0);
    
    // Behavioral features
    double purchaseFreq = calculatePurchaseFrequency(data.purchaseHistory);
    features.push_back(purchaseFreq);
    
    // Preference features
    for (const auto& pref : data.preferences) {
        features.push_back(pref.second);
    }
    
    return features;
}

int DataPreprocessor::calculateAgeGroup(int age) {
    if (age < 18) return 0;
    if (age < 25) return 1;
    if (age < 35) return 2;
    if (age < 45) return 3;
    if (age < 55) return 4;
    if (age < 65) return 5;
    return 6;
}

double DataPreprocessor::calculatePurchaseFrequency(
    const std::vector<std::string>& purchaseHistory) {
    
    return static_cast<double>(purchaseHistory.size());
}

void DataPreprocessor::setNormalizationMethod(const std::string& method) {
    normalizationMethod_ = method;
    LOG_INFO("Normalization method set to: " + method);
}

double DataPreprocessor::minMaxNormalize(double value, double min, double max) {
    if (max - min == 0.0) return 0.0;
    return (value - min) / (max - min);
}

double DataPreprocessor::zScoreNormalize(double value, double mean, double stdDev) {
    if (stdDev == 0.0) return 0.0;
    return (value - mean) / stdDev;
}

} // namespace Preprocessing
} // namespace ConsumerAI
