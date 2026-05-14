#pragma once

#include <string>
#include <vector>
#include <map>
#include "../data_ingestion/DataIngestion.h"

namespace ConsumerAI {
namespace Preprocessing {

struct FeatureVector {
    std::string consumerId;
    std::vector<double> numericalFeatures;
    std::map<std::string, double> categoricalFeatures;
    std::vector<double> behavioralFeatures;
    std::vector<double> temporalFeatures;
};

class FeatureExtractor {
public:
    FeatureExtractor();
    ~FeatureExtractor();

    // Extract various feature types
    FeatureVector extractAllFeatures(const ConsumerData& data);
    std::vector<double> extractDemographicFeatures(const ConsumerData& data);
    std::vector<double> extractBehavioralFeatures(const ConsumerData& data);
    std::vector<double> extractTemporalFeatures(const ConsumerData& data);
    std::map<std::string, double> extractPreferenceFeatures(
        const ConsumerData& data);
    
    // Feature selection
    std::vector<size_t> selectImportantFeatures(
        const std::vector<FeatureVector>& features, 
        size_t topK = 20);
    std::vector<double> calculateFeatureImportance(
        const std::vector<FeatureVector>& features);
    
    // Dimensionality reduction
    std::vector<std::vector<double>> applyPCA(
        const std::vector<std::vector<double>>& features, 
        size_t nComponents);
    
    // Flat feature extraction - returns exactly 32 features per record
    std::vector<double> extractFlatFeaturesVector(const ConsumerData& data);
    
    // Batch extraction to matrix (rows=N records, cols=32 features)
    std::vector<std::vector<double>> extractFeatureMatrix(
        const std::vector<ConsumerData>& records);

private:
    std::vector<std::string> featureNames_;
    std::map<std::string, double> featureWeights_;
    
    double calculateRecencyScore(const std::string& timestamp);
    double calculateFrequencyScore(
        const std::vector<std::string>& purchaseHistory);
    double calculateMonetaryScore(
        const std::vector<std::string>& purchaseHistory);
};

} // namespace Preprocessing
} // namespace ConsumerAI
