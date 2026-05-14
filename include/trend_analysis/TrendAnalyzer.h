#pragma once

#include <string>
#include <vector>
#include <map>
#include "../ml_models/TimeSeriesForecaster.h"

namespace ConsumerAI {
namespace TrendAnalysis {

struct Trend {
    std::string category;
    std::string description;
    double strength; // 0.0 to 1.0
    std::string direction; // "upward", "downward", "stable"
    std::vector<std::string> affectedRegions;
    std::string timeHorizon; // "short-term", "medium-term", "long-term"
    double confidence;
};

struct EmergingPattern {
    std::string patternName;
    std::string description;
    std::vector<std::string> keywords;
    double growthRate;
    std::string marketSegment;
    std::vector<std::string> relatedCategories;
};

class TrendAnalyzer {
public:
    TrendAnalyzer();
    ~TrendAnalyzer();

    // Main trend analysis
    std::vector<Trend> analyzeTrends(
        const std::vector<TimeSeriesData>& marketData);
    std::vector<EmergingPattern> detectEmergingPatterns(
        const std::vector<TimeSeriesData>& marketData);
    
    // Trend classification
    std::string classifyTrend(const TimeSeriesData& data);
    double calculateTrendStrength(const TimeSeriesData& data);
    
    // Cross-category analysis
    std::map<std::string, std::vector<Trend>> analyzeCrossCategoryTrends(
        const std::map<std::string, TimeSeriesData>& categoryData);
    
    // Regional trend analysis
    std::map<std::string, std::vector<Trend>> analyzeRegionalTrends(
        const std::map<std::string, TimeSeriesData>& regionalData);
    
    // Trend forecasting
    std::vector<Trend> forecastFutureTrends(
        const std::vector<TimeSeriesData>& historicalData, 
        int monthsAhead = 6);

private:
    std::unique_ptr<TimeSeriesForecaster> forecaster_;
    
    double calculateMovingAverage(const std::vector<double>& data, int window);
    std::vector<double> calculateGrowthRates(const std::vector<double>& data);
    bool isSignificantChange(double current, double previous, double threshold = 0.05);
    std::vector<std::string> identifyCorrelatedCategories(
        const std::string& category,
        const std::map<std::string, TimeSeriesData>& allData);
};

} // namespace TrendAnalysis
} // namespace ConsumerAI
