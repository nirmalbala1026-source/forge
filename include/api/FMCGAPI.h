#pragma once

#include <string>
#include <vector>
#include <map>
#include "../data_ingestion/DataIngestion.h"
#include "../preprocessing/DataPreprocessor.h"
#include "../ml_models/PurchasePredictor.h"
#include "../trend_analysis/TrendAnalyzer.h"
#include "../recommendation/RecommendationEngine.h"
#include "../consumer_preferences/IndianPreferences.h"

namespace ConsumerAI {
namespace API {

struct APIResponse {
    bool success;
    std::string message;
    std::string data; // JSON string
    int statusCode;
};

struct AnalysisRequest {
    std::string requestId;
    std::string dataSource;
    std::map<std::string, std::string> parameters;
    std::string timestamp;
};

class FMCGAPI {
public:
    FMCGAPI();
    ~FMCGAPI();

    // Initialization
    bool initialize(const std::string& configPath);
    bool shutdown();
    
    // Data ingestion endpoints
    APIResponse ingestData(const std::string& sourcePath, 
                          const std::string& sourceType);
    APIResponse getDataStatistics();
    
    // Prediction endpoints
    APIResponse predictPurchasingBehavior(const std::string& consumerData);
    APIResponse predictBatch(const std::vector<std::string>& consumerDataList);
    
    // Trend analysis endpoints
    APIResponse analyzeTrends(const std::string& timeSeriesData);
    APIResponse detectEmergingPatterns(const std::string& marketData);
    APIResponse getSeasonalInsights(const std::string& region);
    
    // Recommendation endpoints
    APIResponse getRecommendations(const std::string& preferences);
    APIResponse suggestInnovations(const std::string& trendsData);
    APIResponse getPersonalizedRecommendations(const std::string& consumerId);
    
    // Preference endpoints
    APIResponse getConsumerPreferences(const std::string& category);
    APIResponse getRegionalProfile(const std::string& region);
    APIResponse updatePreferences(const std::string& preferenceData);
    
    // Batch processing
    APIResponse runFullAnalysis(const AnalysisRequest& request);
    
    // Model management
    APIResponse trainModels(const std::string& trainingData);
    APIResponse getModelStatus();
    
    // Configuration
    void setAPIKey(const std::string& apiKey) { apiKey_ = apiKey; }
    std::string getAPIVersion() const { return "1.0.0"; }

private:
    std::string apiKey_;
    bool isInitialized_;
    
    // Core components
    std::unique_ptr<DataIngestion::DataIngestion> dataIngestion_;
    std::unique_ptr<Preprocessing::DataPreprocessor> preprocessor_;
    std::unique_ptr<MLModels::PurchasePredictor> predictor_;
    std::unique_ptr<TrendAnalysis::TrendAnalyzer> trendAnalyzer_;
    std::unique_ptr<Recommendation::RecommendationEngine> recommendationEngine_;
    std::unique_ptr<ConsumerPreferences::IndianPreferences> preferences_;
    
    // Helper methods
    APIResponse createSuccessResponse(const std::string& data);
    APIResponse createErrorResponse(const std::string& message);
    std::string serializeToJson(const void* data, const std::string& type);
    void* deserializeFromJson(const std::string& json, const std::string& type);
};

} // namespace API
} // namespace ConsumerAI
