#pragma once

#include <string>
#include <vector>
#include <map>
#include <chrono>
#include <sqlite3.h>

namespace ConsumerAI {
namespace TrendAnalysis {

struct TimePoint {
    std::string date;
    int count;
    
    TimePoint() : count(0) {}
    TimePoint(const std::string& d, int c) : date(d), count(c) {}
};

struct TrendSignal {
    std::string keyword;
    double growth_rate;
    bool spike_detected;
    std::vector<std::string> affected_states;
    std::string first_detected_date;
    double confidence_score;
    std::string trend_type; // "local", "regional", "national_emerging"
    std::string last_updated;
    
    TrendSignal() 
        : growth_rate(0.0), spike_detected(false), confidence_score(0.0), 
          trend_type("local") {}
};

class TrendDetector {
public:
    TrendDetector();
    ~TrendDetector();
    
    // Configuration
    void setZScoreThreshold(double threshold) { zScoreThreshold_ = threshold; }
    void setGrowthWindowWeeks(int weeks) { growthWindowWeeks_ = weeks; }
    void setNationalTrendThreshold(int states) { nationalTrendThreshold_ = states; }
    
    // Core detection methods
    TrendSignal detectTrend(const std::string& keyword,
                           const std::vector<TimePoint>& timeSeries);
    
    std::vector<TrendSignal> detectMultiRegionTrends(
        const std::string& keyword,
        const std::map<std::string, std::vector<TimePoint>>& regionalData);
    
    // Spike detection using Z-score
    bool detectSpike(const std::vector<TimePoint>& timeSeries);
    
    // Growth rate calculation (CAGR)
    double calculateCAGR(const std::vector<TimePoint>& timeSeries, int windowWeeks);
    
    // Multi-region correlation
    bool isNationalEmergingTrend(const std::map<std::string, double>& regionalGrowthRates);
    
    // Persistence
    bool initializeDatabase(const std::string& dbPath);
    bool persistSignal(const TrendSignal& signal);
    bool persistSignals(const std::vector<TrendSignal>& signals);
    
    // Query methods
    std::vector<TrendSignal> getTopTrends(int n = 10, const std::string& region = "");
    std::vector<TrendSignal> getTrendsByKeyword(const std::string& keyword);
    std::vector<TrendSignal> getTrendsByDateRange(const std::string& startDate,
                                                   const std::string& endDate);
    
    // Utility methods
    void clearOldSignals(int daysToKeep = 90);
    bool deleteSignal(const std::string& keyword, const std::string& region = "");

private:
    double zScoreThreshold_;
    int growthWindowWeeks_;
    int nationalTrendThreshold_;
    sqlite3* db_;
    std::string dbPath_;
    bool dbInitialized_;
    
    // Helper methods
    double calculateMean(const std::vector<int>& values);
    double calculateStdDev(const std::vector<int>& values, double mean);
    double calculateZScore(int value, double mean, double stdDev);
    
    std::string getCurrentTimestamp();
    std::string formatDate(const std::string& dateStr);
    int daysBetweenDates(const std::string& date1, const std::string& date2);
    
    bool createTables();
    bool upsertSignal(const TrendSignal& signal);
    std::vector<TrendSignal> querySignals(const std::string& whereClause = "", 
                                          const std::string& orderBy = "",
                                          int limit = 0);
};

} // namespace TrendAnalysis
} // namespace ConsumerAI
