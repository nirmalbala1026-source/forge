#include "trend_analysis/TrendAnalyzer.h"
#include "trend_analysis/PatternDetector.h"
#include "trend_analysis/SeasonalityAnalyzer.h"
#include "ml_models/TimeSeriesForecaster.h"
#include <cassert>

void test_trend_analysis() {
    using namespace ConsumerAI::TrendAnalysis;
    using namespace ConsumerAI::MLModels;
    
    // Test Trend Analyzer
    TrendAnalyzer analyzer;
    
    // Create sample time series data
    std::vector<TimeSeriesData> marketData;
    TimeSeriesData data;
    data.category = "food";
    data.region = "north";
    data.values = {100, 105, 110, 115, 120, 125, 130};
    marketData.push_back(data);
    
    // Test trend analysis
    auto trends = analyzer.analyzeTrends(marketData);
    assert(trends.size() > 0);
    assert(trends[0].category == "food");
    
    // Test Pattern Detector
    PatternDetector detector;
    auto patterns = detector.detectPatterns(data.values);
    
    // Test Seasonality Analyzer
    SeasonalityAnalyzer seasonality;
    auto seasonalComponents = seasonality.analyzeSeasonality(data);
    assert(seasonalComponents.size() > 0);
    
    // Test festival calendar
    auto festivalCalendar = seasonality.getFestivalCalendar();
    assert(festivalCalendar.size() > 0);
    
    std::cout << "Trend Analysis tests completed" << std::endl;
}
