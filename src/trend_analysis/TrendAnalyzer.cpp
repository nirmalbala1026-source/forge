#include "trend_analysis/TrendAnalyzer.h"
#include "utils/Logger.h"
#include <algorithm>
#include <cmath>

namespace ConsumerAI {
namespace TrendAnalysis {

TrendAnalyzer::TrendAnalyzer() {
    forecaster_ = std::make_unique<TimeSeriesForecaster>();
    LOG_INFO("TrendAnalyzer initialized");
}

TrendAnalyzer::~TrendAnalyzer() {
    LOG_INFO("TrendAnalyzer destroyed");
}

std::vector<Trend> TrendAnalyzer::analyzeTrends(
    const std::vector<TimeSeriesData>& marketData) {
    
    LOG_INFO("Analyzing trends for " + std::to_string(marketData.size()) + " data series");
    
    std::vector<Trend> trends;
    
    for (const auto& data : marketData) {
        Trend trend;
        trend.category = data.category;
        trend.strength = calculateTrendStrength(data);
        trend.direction = classifyTrend(data);
        trend.confidence = std::min(1.0, trend.strength);
        
        // Determine time horizon based on trend strength
        if (trend.strength > 0.7) {
            trend.timeHorizon = "long-term";
        } else if (trend.strength > 0.4) {
            trend.timeHorizon = "medium-term";
        } else {
            trend.timeHorizon = "short-term";
        }
        
        trend.affectedRegions.push_back(data.region);
        
        trends.push_back(trend);
    }
    
    LOG_INFO("Identified " + std::to_string(trends.size()) + " trends");
    return trends;
}

std::vector<EmergingPattern> TrendAnalyzer::detectEmergingPatterns(
    const std::vector<TimeSeriesData>& marketData) {
    
    LOG_INFO("Detecting emerging patterns");
    
    std::vector<EmergingPattern> patterns;
    
    for (const auto& data : marketData) {
        auto growthRates = calculateGrowthRates(data.values);
        
        if (!growthRates.empty()) {
            double avgGrowth = 0.0;
            for (double rate : growthRates) {
                avgGrowth += rate;
            }
            avgGrowth /= growthRates.size();
            
            if (avgGrowth > 0.1) { // 10% growth threshold
                EmergingPattern pattern;
                pattern.patternName = "Growth Pattern in " + data.category;
                pattern.description = "Consistent upward trend detected in " + data.category;
                pattern.growthRate = avgGrowth;
                pattern.marketSegment = data.region;
                pattern.relatedCategories.push_back(data.category);
                
                patterns.push_back(pattern);
            }
        }
    }
    
    LOG_INFO("Detected " + std::to_string(patterns.size()) + " emerging patterns");
    return patterns;
}

std::string TrendAnalyzer::classifyTrend(const TimeSeriesData& data) {
    double trend = detectTrend(data);
    
    if (std::abs(trend) < 0.01) {
        return "stable";
    } else if (trend > 0) {
        return "upward";
    } else {
        return "downward";
    }
}

double TrendAnalyzer::calculateTrendStrength(const TimeSeriesData& data) {
    if (data.values.size() < 2) return 0.0;
    
    double trend = detectTrend(data);
    double mean = forecaster_->calculateMean(data.values);
    double stdDev = forecaster_->calculateStdDev(data.values);
    
    // Normalize trend by standard deviation
    double strength = std::abs(trend) / (stdDev + 1e-10);
    return std::min(1.0, strength);
}

std::map<std::string, std::vector<Trend>> TrendAnalyzer::analyzeCrossCategoryTrends(
    const std::map<std::string, TimeSeriesData>& categoryData) {
    
    LOG_INFO("Analyzing cross-category trends");
    
    std::map<std::string, std::vector<Trend>> crossCategoryTrends;
    
    for (const auto& [category, data] : categoryData) {
        std::vector<TimeSeriesData> singleData = {data};
        auto trends = analyzeTrends(singleData);
        
        // Find correlated categories
        auto correlated = identifyCorrelatedCategories(category, categoryData);
        
        for (auto& trend : trends) {
            for (const auto& corrCat : correlated) {
                trend.affectedRegions.push_back(corrCat);
            }
        }
        
        crossCategoryTrends[category] = trends;
    }
    
    return crossCategoryTrends;
}

std::map<std::string, std::vector<Trend>> TrendAnalyzer::analyzeRegionalTrends(
    const std::map<std::string, TimeSeriesData>& regionalData) {
    
    LOG_INFO("Analyzing regional trends");
    
    std::map<std::string, std::vector<Trend>> regionalTrends;
    
    for (const auto& [region, data] : regionalData) {
        std::vector<TimeSeriesData> singleData = {data};
        auto trends = analyzeTrends(singleData);
        
        regionalTrends[region] = trends;
    }
    
    return regionalTrends;
}

std::vector<Trend> TrendAnalyzer::forecastFutureTrends(
    const std::vector<TimeSeriesData>& historicalData, int monthsAhead) {
    
    LOG_INFO("Forecasting future trends for " + std::to_string(monthsAhead) + " months");
    
    std::vector<Trend> forecastedTrends;
    
    for (const auto& data : historicalData) {
        auto forecast = forecaster_->forecast(data, monthsAhead);
        
        Trend trend;
        trend.category = data.category;
        trend.strength = forecast.trend;
        trend.direction = forecast.trend > 0 ? "upward" : "downward";
        trend.timeHorizon = "long-term";
        trend.confidence = 0.7; // Default confidence for forecasts
        trend.affectedRegions.push_back(data.region);
        
        forecastedTrends.push_back(trend);
    }
    
    return forecastedTrends;
}

double TrendAnalyzer::calculateMovingAverage(const std::vector<double>& data, int window) {
    if (data.size() < static_cast<size_t>(window)) return 0.0;
    
    double sum = 0.0;
    for (int i = 0; i < window; ++i) {
        sum += data[data.size() - 1 - i];
    }
    
    return sum / window;
}

std::vector<double> TrendAnalyzer::calculateGrowthRates(const std::vector<double>& data) {
    std::vector<double> growthRates;
    
    if (data.size() < 2) return growthRates;
    
    for (size_t i = 1; i < data.size(); ++i) {
        if (data[i - 1] != 0.0) {
            double rate = (data[i] - data[i - 1]) / std::abs(data[i - 1]);
            growthRates.push_back(rate);
        }
    }
    
    return growthRates;
}

bool TrendAnalyzer::isSignificantChange(double current, double previous, double threshold) {
    if (previous == 0.0) return false;
    double change = std::abs((current - previous) / previous);
    return change > threshold;
}

std::vector<std::string> TrendAnalyzer::identifyCorrelatedCategories(
    const std::string& category,
    const std::map<std::string, TimeSeriesData>& allData) {
    
    std::vector<std::string> correlated;
    
    const auto& mainData = allData.at(category);
    auto mainGrowthRates = calculateGrowthRates(mainData.values);
    
    for (const auto& [catName, catData] : allData) {
        if (catName == category) continue;
        
        auto catGrowthRates = calculateGrowthRates(catData.values);
        
        // Calculate correlation (simplified)
        if (mainGrowthRates.size() == catGrowthRates.size() && !mainGrowthRates.empty()) {
            double correlation = 0.0;
            for (size_t i = 0; i < mainGrowthRates.size(); ++i) {
                correlation += mainGrowthRates[i] * catGrowthRates[i];
            }
            correlation /= mainGrowthRates.size();
            
            if (correlation > 0.5) {
                correlated.push_back(catName);
            }
        }
    }
    
    return correlated;
}

} // namespace TrendAnalysis
} // namespace ConsumerAI
