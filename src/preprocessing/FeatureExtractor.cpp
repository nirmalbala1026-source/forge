#include "preprocessing/FeatureExtractor.h"
#include "utils/Logger.h"
#include <cmath>
#include <algorithm>
#include <numeric>
#include <set>

namespace ConsumerAI {
namespace Preprocessing {

FeatureExtractor::FeatureExtractor() {
    LOG_INFO("FeatureExtractor initialized");
}

FeatureExtractor::~FeatureExtractor() {
    LOG_INFO("FeatureExtractor destroyed");
}

FeatureVector FeatureExtractor::extractAllFeatures(const ConsumerData& data) {
    FeatureVector featureVector;
    featureVector.consumerId = data.consumerId;
    
    featureVector.numericalFeatures = extractDemographicFeatures(data);
    featureVector.behavioralFeatures = extractBehavioralFeatures(data);
    featureVector.temporalFeatures = extractTemporalFeatures(data);
    featureVector.categoricalFeatures = extractPreferenceFeatures(data);
    
    return featureVector;
}

std::vector<double> FeatureExtractor::extractDemographicFeatures(
    const ConsumerData& data) {
    
    std::vector<double> features;
    
    features.push_back(static_cast<double>(data.age));
    features.push_back(data.income);
    features.push_back(data.gender == "male" ? 1.0 : 0.0);
    
    // Age squared for non-linear relationships
    features.push_back(static_cast<double>(data.age * data.age));
    
    // Log income for better distribution
    features.push_back(data.income > 0 ? std::log(data.income) : 0.0);
    
    return features;
}

std::vector<double> FeatureExtractor::extractBehavioralFeatures(
    const ConsumerData& data) {
    
    std::vector<double> features;
    
    // RFM features (Recency, Frequency, Monetary)
    double recency = calculateRecencyScore(data.timestamp);
    double frequency = calculateFrequencyScore(data.purchaseHistory);
    double monetary = calculateMonetaryScore(data.purchaseHistory);
    
    features.push_back(recency);
    features.push_back(frequency);
    features.push_back(monetary);
    
    // Purchase diversity
    std::set<std::string> uniquePurchases(
        data.purchaseHistory.begin(), data.purchaseHistory.end());
    features.push_back(static_cast<double>(uniquePurchases.size()));
    
    return features;
}

std::vector<double> FeatureExtractor::extractTemporalFeatures(
    const ConsumerData& data) {
    
    std::vector<double> features;
    
    // Time-based features
    // In a real implementation, parse timestamp and extract:
    // - Day of week
    // - Month
    // - Season
    // - Is weekend
    // - Is holiday
    
    // For now, placeholder values
    features.push_back(0.0); // Day of week
    features.push_back(0.0); // Month
    features.push_back(0.0); // Season
    
    return features;
}

std::map<std::string, double> FeatureExtractor::extractPreferenceFeatures(
    const ConsumerData& data) {
    
    return data.preferences;
}

std::vector<size_t> FeatureExtractor::selectImportantFeatures(
    const std::vector<FeatureVector>& features, size_t topK) {
    
    LOG_INFO("Selecting top " + std::to_string(topK) + " important features");
    
    auto importance = calculateFeatureImportance(features);
    
    // Sort by importance
    std::vector<std::pair<size_t, double>> indexedImportance;
    for (size_t i = 0; i < importance.size(); ++i) {
        indexedImportance.emplace_back(i, importance[i]);
    }
    
    std::sort(indexedImportance.begin(), indexedImportance.end(),
              [](const auto& a, const auto& b) { return a.second > b.second; });
    
    // Extract top K indices
    std::vector<size_t> selectedIndices;
    for (size_t i = 0; i < std::min(topK, indexedImportance.size()); ++i) {
        selectedIndices.push_back(indexedImportance[i].first);
    }
    
    return selectedIndices;
}

std::vector<double> FeatureExtractor::calculateFeatureImportance(
    const std::vector<FeatureVector>& features) {
    
    // Calculate variance-based importance
    if (features.empty()) return {};
    
    size_t numFeatures = features[0].numericalFeatures.size();
    std::vector<double> importance(numFeatures, 0.0);
    
    for (size_t i = 0; i < numFeatures; ++i) {
        std::vector<double> values;
        for (const auto& fv : features) {
            if (i < fv.numericalFeatures.size()) {
                values.push_back(fv.numericalFeatures[i]);
            }
        }
        
        // Calculate variance as importance
        if (!values.empty()) {
            double mean = 0.0;
            for (double v : values) mean += v;
            mean /= values.size();
            
            double variance = 0.0;
            for (double v : values) {
                variance += (v - mean) * (v - mean);
            }
            variance /= values.size();
            
            importance[i] = variance;
        }
    }
    
    return importance;
}

std::vector<std::vector<double>> FeatureExtractor::applyPCA(
    const std::vector<std::vector<double>>& features, size_t nComponents) {
    
    LOG_INFO("Applying PCA with " + std::to_string(nComponents) + " components");
    
    // Simplified PCA implementation
    // In production, use Eigen library for proper PCA
    
    if (features.empty() || nComponents == 0) return features;
    
    size_t nSamples = features.size();
    size_t nFeatures = features[0].size();
    nComponents = std::min(nComponents, nFeatures);
    
    // Center the data
    std::vector<double> means(nFeatures, 0.0);
    for (const auto& sample : features) {
        for (size_t i = 0; i < nFeatures; ++i) {
            means[i] += sample[i];
        }
    }
    for (auto& mean : means) mean /= nSamples;
    
    std::vector<std::vector<double>> centered = features;
    for (auto& sample : centered) {
        for (size_t i = 0; i < nFeatures; ++i) {
            sample[i] -= means[i];
        }
    }
    
    // For simplicity, return first nComponents features
    // Real PCA would compute eigenvectors
    std::vector<std::vector<double>> reduced;
    for (const auto& sample : centered) {
        std::vector<double> reducedSample(
            sample.begin(), sample.begin() + nComponents);
        reduced.push_back(reducedSample);
    }
    
    LOG_INFO("PCA complete, reduced to " + std::to_string(nComponents) + " dimensions");
    return reduced;
}

std::vector<double> FeatureExtractor::extractFlatFeaturesVector(const ConsumerData& data) {
    std::vector<double> flat;
    flat.reserve(32);
    
    // Demographic features (indices 0-9)
    flat.push_back(static_cast<double>(data.age));                           // 0
    flat.push_back(data.income);                                              // 1
    flat.push_back(data.gender == "male" ? 1.0 : (data.gender == "female" ? 0.0 : 0.5)); // 2
    flat.push_back(static_cast<double>(data.age * data.age));                 // 3
    flat.push_back(data.income > 0 ? std::log(data.income) : 0.0);           // 4
    flat.push_back(data.age > 0 ? 1.0 / data.age : 0.0);                     // 5
    flat.push_back(data.income > 0 ? std::sqrt(data.income) : 0.0);          // 6
    flat.push_back(static_cast<double>(data.age >= 18 && data.age <= 35));   // 7 (young adult)
    flat.push_back(static_cast<double>(data.age >= 36 && data.age <= 55));   // 8 (middle aged)
    flat.push_back(static_cast<double>(data.age > 55));                      // 9 (senior)
    
    // Behavioral features (indices 10-19)
    double recency = calculateRecencyScore(data.timestamp);
    double frequency = calculateFrequencyScore(data.purchaseHistory);
    double monetary = calculateMonetaryScore(data.purchaseHistory);
    std::set<std::string> uniquePurchases(data.purchaseHistory.begin(), data.purchaseHistory.end());
    double diversity = static_cast<double>(uniquePurchases.size());
    
    flat.push_back(recency);                                                   // 10
    flat.push_back(frequency);                                               // 11
    flat.push_back(monetary);                                                // 12
    flat.push_back(diversity);                                               // 13
    flat.push_back(frequency > 0 ? monetary / frequency : 0.0);              // 14 (avg order value)
    flat.push_back(diversity > 0 ? frequency / diversity : 0.0);             // 15 (purchase concentration)
    flat.push_back(recency * frequency);                                      // 16 (RF composite)
    flat.push_back(frequency * monetary);                                     // 17 (FM composite)
    flat.push_back(recency * monetary);                                       // 18 (RM composite)
    flat.push_back(recency * frequency * monetary);                         // 19 (RFM composite)
    
    // Temporal features (indices 20-24)
    flat.push_back(0.0); // day_of_week placeholder                             // 20
    flat.push_back(0.0); // month placeholder                                   // 21
    flat.push_back(0.0); // season placeholder                                  // 22
    flat.push_back(0.0); // is_weekend placeholder                            // 23
    flat.push_back(0.0); // is_holiday placeholder                             // 24
    
    // Preference features (indices 25-31)
    flat.push_back(data.preferences.count("category_food") ? data.preferences.at("category_food") : 0.0);        // 25
    flat.push_back(data.preferences.count("category_personal_care") ? data.preferences.at("category_personal_care") : 0.0); // 26
    flat.push_back(data.preferences.count("category_home_care") ? data.preferences.at("category_home_care") : 0.0);           // 27
    flat.push_back(data.preferences.count("category_beverages") ? data.preferences.at("category_beverages") : 0.0);            // 28
    flat.push_back(data.preferences.count("category_apparel") ? data.preferences.at("category_apparel") : 0.0);              // 29
    flat.push_back(static_cast<double>(data.preferences.size()));                                                         // 30 (total preferences)
    flat.push_back(data.preferences.empty() ? 0.0 : 
        std::accumulate(data.preferences.begin(), data.preferences.end(), 0.0,
            [](double sum, const auto& kv) { return sum + kv.second; }) / data.preferences.size());                       // 31 (avg preference score)
    
    // Ensure exactly 32 features
    while (flat.size() < 32) {
        flat.push_back(0.0);
    }
    if (flat.size() > 32) {
        flat.resize(32);
    }
    
    return flat;
}

std::vector<std::vector<double>> FeatureExtractor::extractFeatureMatrix(
    const std::vector<ConsumerData>& records) {
    
    LOG_INFO("Extracting feature matrix for " + std::to_string(records.size()) + " records");
    
    std::vector<std::vector<double>> matrix;
    matrix.reserve(records.size());
    
    for (const auto& record : records) {
        matrix.push_back(extractFlatFeaturesVector(record));
    }
    
    LOG_INFO("Feature matrix extracted: " + std::to_string(matrix.size()) + " rows x 32 cols");
    return matrix;
}

double FeatureExtractor::calculateRecencyScore(const std::string& timestamp) {
    // In production, parse timestamp and calculate days since last purchase
    // Higher score = more recent purchase
    return 0.5; // Placeholder
}

double FeatureExtractor::calculateFrequencyScore(
    const std::vector<std::string>& purchaseHistory) {
    
    return static_cast<double>(purchaseHistory.size());
}

double FeatureExtractor::calculateMonetaryScore(
    const std::vector<std::string>& purchaseHistory) {
    
    // In production, calculate total spend from purchase history
    return 0.0; // Placeholder
}

} // namespace Preprocessing
} // namespace ConsumerAI
