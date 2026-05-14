#pragma once

#include <string>
#include <vector>
#include <map>
#include "../data_ingestion/DataIngestion.h"

namespace ConsumerAI {
namespace Preprocessing {

struct ProcessedData {
    std::string consumerId;
    std::vector<double> features;
    std::string region;
    std::string category;
    double normalizedIncome;
    int ageGroup;
    std::map<std::string, double> preferenceScores;
};

class DataPreprocessor {
public:
    DataPreprocessor();
    ~DataPreprocessor();

    // Main preprocessing pipeline
    std::vector<ProcessedData> process(const std::vector<ConsumerData>& rawData);
    
    // Individual preprocessing steps
    std::vector<ProcessedData> normalizeFeatures(
        const std::vector<ProcessedData>& data);
    std::vector<ProcessedData> encodeCategorical(
        const std::vector<ProcessedData>& data);
    std::vector<ProcessedData> handleMissingValues(
        const std::vector<ProcessedData>& data);
    
    // Feature engineering
    std::vector<double> extractFeatures(const ConsumerData& data);
    int calculateAgeGroup(int age);
    double calculatePurchaseFrequency(
        const std::vector<std::string>& purchaseHistory);
    
    // Configuration
    void setNormalizationMethod(const std::string& method);
    void setFeatureScaling(bool enable) { enableFeatureScaling_ = enable; }

private:
    std::string normalizationMethod_;
    bool enableFeatureScaling_;
    std::map<std::string, int> categoricalEncoding_;
    
    double minMaxNormalize(double value, double min, double max);
    double zScoreNormalize(double value, double mean, double stdDev);
};

} // namespace Preprocessing
} // namespace ConsumerAI
