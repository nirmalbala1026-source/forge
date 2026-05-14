#include "trend_analysis/TrendDetector.h"
#include "utils/Logger.h"
#include <algorithm>
#include <cmath>
#include <sstream>
#include <iomanip>
#include <ctime>

namespace ConsumerAI {
namespace TrendAnalysis {

TrendDetector::TrendDetector() 
    : zScoreThreshold_(2.5), growthWindowWeeks_(4), nationalTrendThreshold_(3),
      db_(nullptr), dbInitialized_(false) {
    LOG_INFO("TrendDetector initialized");
}

TrendDetector::~TrendDetector() {
    if (db_) {
        sqlite3_close(db_);
    }
    LOG_INFO("TrendDetector destroyed");
}

TrendSignal TrendDetector::detectTrend(const std::string& keyword,
                                      const std::vector<TimePoint>& timeSeries) {
    LOG_INFO("Detecting trend for keyword: " + keyword);
    
    TrendSignal signal;
    signal.keyword = keyword;
    signal.first_detected_date = timeSeries.empty() ? "" : timeSeries[0].date;
    signal.last_updated = getCurrentTimestamp();
    
    // Detect spike
    signal.spike_detected = detectSpike(timeSeries);
    
    // Calculate growth rate
    signal.growth_rate = calculateCAGR(timeSeries, growthWindowWeeks_);
    
    // Determine trend type
    if (signal.growth_rate > 0.5) {
        signal.trend_type = "local";
    } else if (signal.growth_rate > 0.2) {
        signal.trend_type = "emerging";
    } else {
        signal.trend_type = "stable";
    }
    
    // Calculate confidence score
    double spikeWeight = signal.spike_detected ? 0.4 : 0.0;
    double growthWeight = std::min(1.0, signal.growth_rate * 2.0) * 0.6;
    signal.confidence_score = spikeWeight + growthWeight;
    
    LOG_INFO("Trend detected - Growth: " + std::to_string(signal.growth_rate) + 
             ", Spike: " + (signal.spike_detected ? "yes" : "no") +
             ", Confidence: " + std::to_string(signal.confidence_score));
    
    return signal;
}

std::vector<TrendSignal> TrendDetector::detectMultiRegionTrends(
    const std::string& keyword,
    const std::map<std::string, std::vector<TimePoint>>& regionalData) {
    
    LOG_INFO("Detecting multi-region trends for keyword: " + keyword);
    
    std::map<std::string, double> regionalGrowthRates;
    std::vector<TrendSignal> regionalSignals;
    
    // Analyze each region
    for (const auto& [state, timeSeries] : regionalData) {
        TrendSignal signal = detectTrend(keyword, timeSeries);
        signal.affected_states.push_back(state);
        regionalGrowthRates[state] = signal.growth_rate;
        regionalSignals.push_back(signal);
    }
    
    // Check if it's a national emerging trend
    bool isNational = isNationalEmergingTrend(regionalGrowthRates);
    
    // Update all signals with national flag if applicable
    if (isNational) {
        for (auto& signal : regionalSignals) {
            signal.trend_type = "national_emerging";
            signal.confidence_score = std::min(1.0, signal.confidence_score + 0.2);
        }
    }
    
    // Aggregate affected states
    std::vector<std::string> allStates;
    for (const auto& [state, _] : regionalData) {
        allStates.push_back(state);
    }
    
    // Create aggregated signal
    TrendSignal aggregatedSignal;
    aggregatedSignal.keyword = keyword;
    aggregatedSignal.trend_type = isNational ? "national_emerging" : "regional";
    aggregatedSignal.affected_states = allStates;
    aggregatedSignal.first_detected_date = regionalSignals.empty() ? "" : 
        regionalSignals[0].first_detected_date;
    aggregatedSignal.last_updated = getCurrentTimestamp();
    
    // Calculate average growth rate
    double totalGrowth = 0.0;
    for (const auto& [_, rate] : regionalGrowthRates) {
        totalGrowth += rate;
    }
    aggregatedSignal.growth_rate = regionalGrowthRates.empty() ? 0.0 : 
        totalGrowth / regionalGrowthRates.size();
    
    // Check if any region has a spike
    aggregatedSignal.spike_detected = false;
    for (const auto& signal : regionalSignals) {
        if (signal.spike_detected) {
            aggregatedSignal.spike_detected = true;
            break;
        }
    }
    
    // Calculate confidence based on number of rising regions
    int risingRegions = 0;
    for (const auto& [_, rate] : regionalGrowthRates) {
        if (rate > 0.2) risingRegions++;
    }
    aggregatedSignal.confidence_score = static_cast<double>(risingRegions) / 
                                      regionalData.size();
    
    LOG_INFO("Multi-region analysis complete - Type: " + aggregatedSignal.trend_type +
             ", Rising regions: " + std::to_string(risingRegions));
    
    return {aggregatedSignal};
}

bool TrendDetector::detectSpike(const std::vector<TimePoint>& timeSeries) {
    if (timeSeries.size() < 3) {
        LOG_WARNING("Insufficient data for spike detection");
        return false;
    }
    
    // Extract counts
    std::vector<int> counts;
    for (const auto& point : timeSeries) {
        counts.push_back(point.count);
    }
    
    // Calculate mean and standard deviation
    double mean = calculateMean(counts);
    double stdDev = calculateStdDev(counts, mean);
    
    if (stdDev == 0.0) {
        return false;
    }
    
    // Check if the latest value is a spike
    int latestValue = counts.back();
    double zScore = calculateZScore(latestValue, mean, stdDev);
    
    bool isSpike = std::abs(zScore) > zScoreThreshold_;
    
    if (isSpike) {
        LOG_INFO("Spike detected - Z-score: " + std::to_string(zScore));
    }
    
    return isSpike;
}

double TrendDetector::calculateCAGR(const std::vector<TimePoint>& timeSeries, 
                                    int windowWeeks) {
    if (timeSeries.size() < 2) {
        LOG_WARNING("Insufficient data for CAGR calculation");
        return 0.0;
    }
    
    // Find the data points within the window
    std::string endDate = timeSeries.back().date;
    std::string startDate = "";
    
    // Calculate start date (window weeks ago)
    // Simplified: just take the first point and last point within window
    size_t startIndex = 0;
    if (timeSeries.size() > static_cast<size_t>(windowWeeks)) {
        startIndex = timeSeries.size() - windowWeeks - 1;
    }
    
    int startValue = timeSeries[startIndex].count;
    int endValue = timeSeries.back().count;
    
    if (startValue <= 0) {
        LOG_WARNING("Invalid start value for CAGR calculation");
        return 0.0;
    }
    
    // Calculate CAGR: (End/Start)^(1/n) - 1
    int periods = timeSeries.size() - startIndex - 1;
    if (periods <= 0) periods = 1;
    
    double ratio = static_cast<double>(endValue) / startValue;
    double cagr = std::pow(ratio, 1.0 / periods) - 1.0;
    
    LOG_INFO("CAGR calculated: " + std::to_string(cagr) + 
             " (Start: " + std::to_string(startValue) + 
             ", End: " + std::to_string(endValue) + 
             ", Periods: " + std::to_string(periods) + ")");
    
    return cagr;
}

bool TrendDetector::isNationalEmergingTrend(
    const std::map<std::string, double>& regionalGrowthRates) {
    
    if (regionalGrowthRates.size() < static_cast<size_t>(nationalTrendThreshold_)) {
        return false;
    }
    
    int risingStates = 0;
    for (const auto& [state, growthRate] : regionalGrowthRates) {
        if (growthRate > 0.2) { // 20% growth threshold
            risingStates++;
        }
    }
    
    bool isNational = risingStates >= nationalTrendThreshold_;
    
    if (isNational) {
        LOG_INFO("National emerging trend detected - Rising states: " + 
                 std::to_string(risingStates));
    }
    
    return isNational;
}

bool TrendDetector::initializeDatabase(const std::string& dbPath) {
    LOG_INFO("Initializing database: " + dbPath);
    
    dbPath_ = dbPath;
    int rc = sqlite3_open(dbPath.c_str(), &db_);
    
    if (rc != SQLITE_OK) {
        LOG_ERROR("Failed to open database: " + std::string(sqlite3_errmsg(db_)));
        return false;
    }
    
    if (!createTables()) {
        LOG_ERROR("Failed to create database tables");
        return false;
    }
    
    dbInitialized_ = true;
    LOG_INFO("Database initialized successfully");
    return true;
}

bool TrendDetector::persistSignal(const TrendSignal& signal) {
    if (!dbInitialized_) {
        LOG_ERROR("Database not initialized");
        return false;
    }
    
    LOG_INFO("Persisting signal for keyword: " + signal.keyword);
    return upsertSignal(signal);
}

bool TrendDetector::persistSignals(const std::vector<TrendSignal>& signals) {
    if (!dbInitialized_) {
        LOG_ERROR("Database not initialized");
        return false;
    }
    
    LOG_INFO("Persisting " + std::to_string(signals.size()) + " signals");
    
    bool allSuccess = true;
    for (const auto& signal : signals) {
        if (!upsertSignal(signal)) {
            allSuccess = false;
        }
    }
    
    return allSuccess;
}

std::vector<TrendSignal> TrendDetector::getTopTrends(int n, const std::string& region) {
    LOG_INFO("Getting top " + std::to_string(n) + " trends" + 
             (region.empty() ? "" : " for region: " + region));
    
    std::string whereClause = "";
    if (!region.empty()) {
        whereClause = "WHERE keyword LIKE '%" + region + "%' OR trend_type = '" + region + "'";
    }
    
    std::string orderBy = "ORDER BY growth_rate DESC";
    return querySignals(whereClause, orderBy, n);
}

std::vector<TrendSignal> TrendDetector::getTrendsByKeyword(const std::string& keyword) {
    LOG_INFO("Getting trends for keyword: " + keyword);
    
    std::string whereClause = "WHERE keyword = '" + keyword + "'";
    std::string orderBy = "ORDER BY last_updated DESC";
    
    return querySignals(whereClause, orderBy);
}

std::vector<TrendSignal> TrendDetector::getTrendsByDateRange(const std::string& startDate,
                                                              const std::string& endDate) {
    LOG_INFO("Getting trends from " + startDate + " to " + endDate);
    
    std::string whereClause = "WHERE first_detected_date >= '" + startDate + 
                             "' AND first_detected_date <= '" + endDate + "'";
    std::string orderBy = "ORDER BY growth_rate DESC";
    
    return querySignals(whereClause, orderBy);
}

void TrendDetector::clearOldSignals(int daysToKeep) {
    if (!dbInitialized_) {
        LOG_ERROR("Database not initialized");
        return;
    }
    
    LOG_INFO("Clearing signals older than " + std::to_string(daysToKeep) + " days");
    
    std::string cutoffDate = getCurrentTimestamp();
    // Simplified: just delete all old records
    // In production, calculate actual cutoff date
    
    std::string sql = "DELETE FROM trend_signals WHERE last_updated < datetime('now', '-' || " +
                      std::to_string(daysToKeep) + " || ' days')";
    
    char* errMsg = nullptr;
    int rc = sqlite3_exec(db_, sql.c_str(), nullptr, nullptr, &errMsg);
    
    if (rc != SQLITE_OK) {
        LOG_ERROR("Failed to clear old signals: " + std::string(errMsg));
        sqlite3_free(errMsg);
    } else {
        LOG_INFO("Old signals cleared successfully");
    }
}

bool TrendDetector::deleteSignal(const std::string& keyword, const std::string& region) {
    if (!dbInitialized_) {
        LOG_ERROR("Database not initialized");
        return false;
    }
    
    LOG_INFO("Deleting signal for keyword: " + keyword);
    
    std::string sql = "DELETE FROM trend_signals WHERE keyword = '" + keyword + "'";
    if (!region.empty()) {
        sql += " AND trend_type = '" + region + "'";
    }
    
    char* errMsg = nullptr;
    int rc = sqlite3_exec(db_, sql.c_str(), nullptr, nullptr, &errMsg);
    
    if (rc != SQLITE_OK) {
        LOG_ERROR("Failed to delete signal: " + std::string(errMsg));
        sqlite3_free(errMsg);
        return false;
    }
    
    LOG_INFO("Signal deleted successfully");
    return true;
}

double TrendDetector::calculateMean(const std::vector<int>& values) {
    if (values.empty()) return 0.0;
    
    double sum = 0.0;
    for (int value : values) {
        sum += value;
    }
    
    return sum / values.size();
}

double TrendDetector::calculateStdDev(const std::vector<int>& values, double mean) {
    if (values.empty()) return 0.0;
    
    double variance = 0.0;
    for (int value : values) {
        variance += (value - mean) * (value - mean);
    }
    variance /= values.size();
    
    return std::sqrt(variance);
}

double TrendDetector::calculateZScore(int value, double mean, double stdDev) {
    if (stdDev == 0.0) return 0.0;
    return (value - mean) / stdDev;
}

std::string TrendDetector::getCurrentTimestamp() {
    auto now = std::chrono::system_clock::now();
    auto time = std::chrono::system_clock::to_time_t(now);
    
    std::stringstream ss;
    ss << std::put_time(std::localtime(&time), "%Y-%m-%d %H:%M:%S");
    
    return ss.str();
}

std::string TrendDetector::formatDate(const std::string& dateStr) {
    // Simplified date formatting
    return dateStr;
}

int TrendDetector::daysBetweenDates(const std::string& date1, const std::string& date2) {
    // Simplified date difference calculation
    // In production, use proper date library
    return 0;
}

bool TrendDetector::createTables() {
    const char* sql = R"(
        CREATE TABLE IF NOT EXISTS trend_signals (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            keyword TEXT NOT NULL,
            growth_rate REAL NOT NULL,
            spike_detected INTEGER NOT NULL,
            affected_states TEXT,
            first_detected_date TEXT,
            confidence_score REAL NOT NULL,
            trend_type TEXT NOT NULL,
            last_updated TEXT NOT NULL,
            UNIQUE(keyword, trend_type)
        );
        
        CREATE INDEX IF NOT EXISTS idx_keyword ON trend_signals(keyword);
        CREATE INDEX IF NOT EXISTS idx_growth_rate ON trend_signals(growth_rate);
        CREATE INDEX IF NOT EXISTS idx_trend_type ON trend_signals(trend_type);
        CREATE INDEX IF NOT EXISTS idx_last_updated ON trend_signals(last_updated);
    )";
    
    char* errMsg = nullptr;
    int rc = sqlite3_exec(db_, sql, nullptr, nullptr, &errMsg);
    
    if (rc != SQLITE_OK) {
        LOG_ERROR("Failed to create tables: " + std::string(errMsg));
        sqlite3_free(errMsg);
        return false;
    }
    
    LOG_INFO("Database tables created successfully");
    return true;
}

bool TrendDetector::upsertSignal(const TrendSignal& signal) {
    // Serialize affected states
    std::string statesStr;
    for (size_t i = 0; i < signal.affected_states.size(); ++i) {
        statesStr += signal.affected_states[i];
        if (i < signal.affected_states.size() - 1) {
            statesStr += ",";
        }
    }
    
    std::string sql = R"(
        INSERT INTO trend_signals 
        (keyword, growth_rate, spike_detected, affected_states, first_detected_date, 
         confidence_score, trend_type, last_updated)
        VALUES (?, ?, ?, ?, ?, ?, ?, ?)
        ON CONFLICT(keyword, trend_type) 
        DO UPDATE SET 
            growth_rate = excluded.growth_rate,
            spike_detected = excluded.spike_detected,
            affected_states = excluded.affected_states,
            first_detected_date = excluded.first_detected_date,
            confidence_score = excluded.confidence_score,
            last_updated = excluded.last_updated
    )";
    
    sqlite3_stmt* stmt;
    int rc = sqlite3_prepare_v2(db_, sql.c_str(), -1, &stmt, nullptr);
    
    if (rc != SQLITE_OK) {
        LOG_ERROR("Failed to prepare statement: " + std::string(sqlite3_errmsg(db_)));
        return false;
    }
    
    sqlite3_bind_text(stmt, 1, signal.keyword.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_double(stmt, 2, signal.growth_rate);
    sqlite3_bind_int(stmt, 3, signal.spike_detected ? 1 : 0);
    sqlite3_bind_text(stmt, 4, statesStr.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 5, signal.first_detected_date.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_double(stmt, 6, signal.confidence_score);
    sqlite3_bind_text(stmt, 7, signal.trend_type.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 8, signal.last_updated.c_str(), -1, SQLITE_STATIC);
    
    rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    
    if (rc != SQLITE_DONE) {
        LOG_ERROR("Failed to execute statement: " + std::string(sqlite3_errmsg(db_)));
        return false;
    }
    
    LOG_INFO("Signal upserted successfully: " + signal.keyword);
    return true;
}

std::vector<TrendSignal> TrendDetector::querySignals(const std::string& whereClause,
                                                     const std::string& orderBy,
                                                     int limit) {
    std::vector<TrendSignal> signals;
    
    std::string sql = "SELECT keyword, growth_rate, spike_detected, affected_states, "
                     "first_detected_date, confidence_score, trend_type, last_updated "
                     "FROM trend_signals";
    
    if (!whereClause.empty()) {
        sql += " " + whereClause;
    }
    
    if (!orderBy.empty()) {
        sql += " " + orderBy;
    }
    
    if (limit > 0) {
        sql += " LIMIT " + std::to_string(limit);
    }
    
    sqlite3_stmt* stmt;
    int rc = sqlite3_prepare_v2(db_, sql.c_str(), -1, &stmt, nullptr);
    
    if (rc != SQLITE_OK) {
        LOG_ERROR("Failed to prepare query: " + std::string(sqlite3_errmsg(db_)));
        return signals;
    }
    
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        TrendSignal signal;
        signal.keyword = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
        signal.growth_rate = sqlite3_column_double(stmt, 1);
        signal.spike_detected = sqlite3_column_int(stmt, 2) != 0;
        
        const char* statesStr = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 3));
        if (statesStr) {
            std::stringstream ss(statesStr);
            std::string state;
            while (std::getline(ss, state, ',')) {
                signal.affected_states.push_back(state);
            }
        }
        
        signal.first_detected_date = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 4));
        signal.confidence_score = sqlite3_column_double(stmt, 5);
        signal.trend_type = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 6));
        signal.last_updated = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 7));
        
        signals.push_back(signal);
    }
    
    sqlite3_finalize(stmt);
    
    LOG_INFO("Query returned " + std::to_string(signals.size()) + " signals");
    return signals;
}

} // namespace TrendAnalysis
} // namespace ConsumerAI
