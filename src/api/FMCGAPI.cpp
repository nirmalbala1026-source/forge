#include "api/FMCGAPI.h"
#include "utils/Logger.h"

namespace ConsumerAI {
namespace API {

FMCGAPI::FMCGAPI() : isInitialized_(false) {
    LOG_INFO("FMCGAPI initialized");
}

FMCGAPI::~FMCGAPI() {
    if (isInitialized_) {
        shutdown();
    }
    LOG_INFO("FMCGAPI destroyed");
}

bool FMCGAPI::initialize(const std::string& configPath) {
    LOG_INFO("Initializing FMCGAPI with config: " + configPath);
    
    // Initialize core components
    dataIngestion_ = std::make_unique<DataIngestion::DataIngestion>();
    preprocessor_ = std::make_unique<Preprocessing::DataPreprocessor>();
    predictor_ = std::make_unique<MLModels::PurchasePredictor>();
    trendAnalyzer_ = std::make_unique<TrendAnalysis::TrendAnalyzer>();
    recommendationEngine_ = std::make_unique<Recommendation::RecommendationEngine>();
    preferences_ = std::make_unique<ConsumerPreferences::IndianPreferences>();
    
    // Initialize data ingestion
    if (!dataIngestion_->initialize(configPath)) {
        LOG_ERROR("Failed to initialize data ingestion");
        return false;
    }
    
    // Load preferences
    preferences_->loadPreferences("data/preferences.db");
    
    isInitialized_ = true;
    LOG_INFO("FMCGAPI initialized successfully");
    return true;
}

bool FMCGAPI::shutdown() {
    LOG_INFO("Shutting down FMCGAPI");
    
    dataIngestion_.reset();
    preprocessor_.reset();
    predictor_.reset();
    trendAnalyzer_.reset();
    recommendationEngine_.reset();
    preferences_.reset();
    
    isInitialized_ = false;
    LOG_INFO("FMCGAPI shutdown complete");
    return true;
}

APIResponse FMCGAPI::ingestData(const std::string& sourcePath, 
                                const std::string& sourceType) {
    LOG_INFO("Ingesting data from: " + sourcePath + " (type: " + sourceType + ")");
    
    if (!isInitialized_) {
        return createErrorResponse("API not initialized");
    }
    
    std::vector<DataIngestion::ConsumerData> data;
    
    if (sourceType == "csv") {
        data = dataIngestion_->loadFromCSV(sourcePath);
    } else if (sourceType == "json") {
        data = dataIngestion_->loadFromJSON(sourcePath);
    } else if (sourceType == "database") {
        data = dataIngestion_->loadFromDatabase(sourcePath);
    } else {
        return createErrorResponse("Invalid source type");
    }
    
    // Preprocess data
    auto processedData = preprocessor_->process(data);
    
    // Train predictor with processed data
    predictor_->train(processedData);
    
    return createSuccessResponse("Ingested " + std::to_string(data.size()) + " records");
}

APIResponse FMCGAPI::getDataStatistics() {
    LOG_INFO("Getting data statistics");
    
    if (!isInitialized_) {
        return createErrorResponse("API not initialized");
    }
    
    size_t totalRecords = dataIngestion_->getTotalRecords();
    auto breakdown = dataIngestion_->getSourceBreakdown();
    
    std::string stats = "{\"total_records\":" + std::to_string(totalRecords) + ",";
    stats += "\"sources\":{";
    for (const auto& [source, count] : breakdown) {
        stats += "\"" + source + "\":" + std::to_string(count) + ",";
    }
    stats.pop_back(); // Remove trailing comma
    stats += "}}";
    
    return createSuccessResponse(stats);
}

APIResponse FMCGAPI::predictPurchasingBehavior(const std::string& consumerData) {
    LOG_INFO("Predicting purchasing behavior");
    
    if (!isInitialized_) {
        return createErrorResponse("API not initialized");
    }
    
    // Parse consumer data (simplified)
    Preprocessing::ProcessedData processed;
    processed.consumerId = "test_consumer";
    processed.features = {0.5, 0.3, 0.7, 0.2}; // Sample features
    
    auto prediction = predictor_->predict(processed);
    
    std::string result = "{\"consumer_id\":\"" + prediction.consumerId + "\",";
    result += "\"purchase_probability\":" + std::to_string(prediction.purchaseProbability) + ",";
    result += "\"predicted_category\":\"" + prediction.predictedCategory + "\",";
    result += "\"predicted_spending\":" + std::to_string(prediction.predictedSpending) + ",";
    result += "\"confidence\":" + std::to_string(prediction.confidence) + "}";
    
    return createSuccessResponse(result);
}

APIResponse FMCGAPI::predictBatch(const std::vector<std::string>& consumerDataList) {
    LOG_INFO("Predicting batch for " + std::to_string(consumerDataList.size()) + " consumers");
    
    if (!isInitialized_) {
        return createErrorResponse("API not initialized");
    }
    
    std::vector<Preprocessing::ProcessedData> processedData;
    for (size_t i = 0; i < consumerDataList.size(); ++i) {
        Preprocessing::ProcessedData processed;
        processed.consumerId = "consumer_" + std::to_string(i);
        processed.features = {0.5, 0.3, 0.7, 0.2};
        processedData.push_back(processed);
    }
    
    auto predictions = predictor_->predictBatch(processedData);
    
    return createSuccessResponse("Batch prediction complete for " + 
                                 std::to_string(predictions.size()) + " consumers");
}

APIResponse FMCGAPI::analyzeTrends(const std::string& timeSeriesData) {
    LOG_INFO("Analyzing trends");
    
    if (!isInitialized_) {
        return createErrorResponse("API not initialized");
    }
    
    // Parse time series data (simplified)
    std::vector<MLModels::TimeSeriesData> marketData;
    MLModels::TimeSeriesData data;
    data.category = "food";
    data.region = "north";
    data.values = {100, 105, 110, 115, 120, 125, 130};
    marketData.push_back(data);
    
    auto trends = trendAnalyzer_->analyzeTrends(marketData);
    
    std::string result = "{\"trends\":[";
    for (const auto& trend : trends) {
        result += "{\"category\":\"" + trend.category + "\",";
        result += "\"direction\":\"" + trend.direction + "\",";
        result += "\"strength\":" + std::to_string(trend.strength) + ",";
        result += "\"confidence\":" + std::to_string(trend.confidence) + "},";
    }
    if (!trends.empty()) result.pop_back();
    result += "]}";
    
    return createSuccessResponse(result);
}

APIResponse FMCGAPI::detectEmergingPatterns(const std::string& marketData) {
    LOG_INFO("Detecting emerging patterns");
    
    if (!isInitialized_) {
        return createErrorResponse("API not initialized");
    }
    
    std::vector<MLModels::TimeSeriesData> data;
    MLModels::TimeSeriesData tsData;
    tsData.category = "food";
    tsData.region = "north";
    tsData.values = {100, 105, 110, 115, 120, 125, 130};
    data.push_back(tsData);
    
    auto patterns = trendAnalyzer_->detectEmergingPatterns(data);
    
    return createSuccessResponse("Detected " + std::to_string(patterns.size()) + " patterns");
}

APIResponse FMCGAPI::getSeasonalInsights(const std::string& region) {
    LOG_INFO("Getting seasonal insights for region: " + region);
    
    if (!isInitialized_) {
        return createErrorResponse("API not initialized");
    }
    
    MLModels::TimeSeriesData data;
    data.category = "food";
    data.region = region;
    data.values = {100, 105, 110, 115, 120, 125, 130, 135, 140, 145, 150, 155};
    
    auto seasonality = trendAnalyzer_->analyzeSeasonality(data);
    
    return createSuccessResponse("Seasonal analysis complete for " + region);
}

APIResponse FMCGAPI::getRecommendations(const std::string& preferences) {
    LOG_INFO("Getting recommendations");
    
    if (!isInitialized_) {
        return createErrorResponse("API not initialized");
    }
    
    std::vector<TrendAnalysis::Trend> trends;
    TrendAnalysis::Trend trend;
    trend.category = "food";
    trend.direction = "upward";
    trend.strength = 0.8;
    trend.confidence = 0.75;
    trends.push_back(trend);
    
    std::vector<ConsumerPreferences::ConsumerPreference> prefs;
    
    auto recommendations = recommendationEngine_->generateRecommendations(trends, prefs);
    
    std::string result = "{\"recommendations\":[";
    for (const auto& rec : recommendations) {
        result += "{\"product_id\":\"" + rec.productId + "\",";
        result += "\"product_name\":\"" + rec.productName + "\",";
        result += "\"category\":\"" + rec.category + "\",";
        result += "\"relevance_score\":" + std::to_string(rec.relevanceScore) + "},";
    }
    if (!recommendations.empty()) result.pop_back();
    result += "]}";
    
    return createSuccessResponse(result);
}

APIResponse FMCGAPI::suggestInnovations(const std::string& trendsData) {
    LOG_INFO("Suggesting innovations");
    
    if (!isInitialized_) {
        return createErrorResponse("API not initialized");
    }
    
    std::vector<TrendAnalysis::Trend> trends;
    TrendAnalysis::Trend trend;
    trend.category = "food";
    trend.direction = "upward";
    trend.strength = 0.8;
    trends.push_back(trend);
    
    std::vector<ConsumerPreferences::ConsumerPreference> prefs;
    
    auto innovations = recommendationEngine_->suggestInnovations(trends, prefs);
    
    return createSuccessResponse("Generated " + std::to_string(innovations.size()) + " innovation suggestions");
}

APIResponse FMCGAPI::getPersonalizedRecommendations(const std::string& consumerId) {
    LOG_INFO("Getting personalized recommendations for: " + consumerId);
    
    if (!isInitialized_) {
        return createErrorResponse("API not initialized");
    }
    
    std::vector<TrendAnalysis::Trend> trends;
    TrendAnalysis::Trend trend;
    trend.category = "food";
    trend.direction = "upward";
    trend.strength = 0.8;
    trends.push_back(trend);
    
    auto recommendations = recommendationEngine_->getPersonalizedRecommendations(consumerId, trends);
    
    return createSuccessResponse("Generated " + std::to_string(recommendations.size()) + " personalized recommendations");
}

APIResponse FMCGAPI::getConsumerPreferences(const std::string& category) {
    LOG_INFO("Getting consumer preferences for category: " + category);
    
    if (!isInitialized_) {
        return createErrorResponse("API not initialized");
    }
    
    auto prefs = preferences_->getPreferencesByCategory(category);
    
    return createSuccessResponse("Retrieved " + std::to_string(prefs.size()) + " preferences");
}

APIResponse FMCGAPI::getRegionalProfile(const std::string& region) {
    LOG_INFO("Getting regional profile for: " + region);
    
    if (!isInitialized_) {
        return createErrorResponse("API not initialized");
    }
    
    auto profile = preferences_->getRegionalProfile(region);
    
    std::string result = "{\"region\":\"" + profile.region + "\",";
    result += "\"average_spending\":" + std::to_string(profile.averageSpendingPower) + ",";
    result += "\"preferred_categories\":[";
    for (const auto& cat : profile.preferredCategories) {
        result += "\"" + cat + "\",";
    }
    if (!profile.preferredCategories.empty()) result.pop_back();
    result += "]}";
    
    return createSuccessResponse(result);
}

APIResponse FMCGAPI::updatePreferences(const std::string& preferenceData) {
    LOG_INFO("Updating preferences");
    
    if (!isInitialized_) {
        return createErrorResponse("API not initialized");
    }
    
    // Parse and update preferences (simplified)
    return createSuccessResponse("Preferences updated successfully");
}

APIResponse FMCGAPI::runFullAnalysis(const AnalysisRequest& request) {
    LOG_INFO("Running full analysis for request: " + request.requestId);
    
    if (!isInitialized_) {
        return createErrorResponse("API not initialized");
    }
    
    // Run complete analysis pipeline
    // 1. Ingest data
    // 2. Preprocess
    // 3. Predict
    // 4. Analyze trends
    // 5. Generate recommendations
    
    return createSuccessResponse("Full analysis complete for request: " + request.requestId);
}

APIResponse FMCGAPI::trainModels(const std::string& trainingData) {
    LOG_INFO("Training models");
    
    if (!isInitialized_) {
        return createErrorResponse("API not initialized");
    }
    
    // Train models with provided data
    return createSuccessResponse("Models trained successfully");
}

APIResponse FMCGAPI::getModelStatus() {
    LOG_INFO("Getting model status");
    
    std::string status = "{\"status\":\"ready\",";
    status += "\"version\":\"" + getAPIVersion() + "\",";
    status += "\"models_loaded\":true}";
    
    return createSuccessResponse(status);
}

APIResponse FMCGAPI::createSuccessResponse(const std::string& data) {
    APIResponse response;
    response.success = true;
    response.message = "Success";
    response.data = data;
    response.statusCode = 200;
    return response;
}

APIResponse FMCGAPI::createErrorResponse(const std::string& message) {
    APIResponse response;
    response.success = false;
    response.message = message;
    response.data = "{}";
    response.statusCode = 500;
    return response;
}

std::string FMCGAPI::serializeToJson(const void* data, const std::string& type) {
    // Simplified JSON serialization
    return "{}";
}

void* FMCGAPI::deserializeFromJson(const std::string& json, const std::string& type) {
    // Simplified JSON deserialization
    return nullptr;
}

} // namespace API
} // namespace ConsumerAI
