#pragma once

#include <string>
#include <vector>
#include <map>
#include <chrono>

namespace ConsumerAI {
namespace TrendAnalysis {

// Festival definition
struct Festival {
    std::string name;
    std::string region; // "all" for national festivals, or specific region
    std::string date;   // ISO format: YYYY-MM-DD
    double impact_score; // 0.0 to 1.0
    std::vector<std::string> high_impact_categories;
    std::vector<std::string> medium_impact_categories;
    std::vector<std::string> low_impact_categories;
    
    Festival() : impact_score(0.0) {}
};

// Category sensitivity levels
enum class SensitivityLevel {
    NONE = 0,
    LOW = 1,
    MEDIUM = 2,
    HIGH = 3,
    VERY_HIGH = 4
};

// Category sensitivity configuration
struct CategorySensitivity {
    std::string category;
    SensitivityLevel level;
    double base_multiplier; // e.g., 1.5 for high, 1.2 for medium, 1.05 for low
    
    CategorySensitivity() : level(SensitivityLevel::NONE), base_multiplier(1.0) {}
};

// Proximity configuration
struct ProximityConfig {
    int full_boost_days;     // Days with full boost (±3 days)
    int decay_start_days;    // Days where decay starts (±14 days)
    double decay_rate;       // Linear decay rate per day
    
    ProximityConfig() : full_boost_days(3), decay_start_days(14), decay_rate(0.1) {}
};

class FestivalBooster {
public:
    FestivalBooster();
    ~FestivalBooster();
    
    // Configuration
    void setProximityConfig(const ProximityConfig& config);
    void setDefaultMultiplier(double multiplier) { defaultMultiplier_ = multiplier; }
    
    // Data loading
    bool loadCalendar(const std::string& path);
    bool loadCategorySensitivity(const std::string& path);
    
    // Core calculation
    double getFestivalMultiplier(const std::string& region, 
                                const std::string& date,
                                const std::string& sku_category);
    
    // Apply to forecast
    std::vector<double> applyToForecast(const std::vector<double>& forecast_units,
                                       const std::string& region,
                                       const std::string& sku_category,
                                       const std::string& start_date);
    
    // Utility methods
    int daysBetween(const std::string& date1, const std::string& date2);
    bool isFestivalPeriod(const std::string& region, const std::string& date);
    std::vector<Festival> getUpcomingFestivals(const std::string& region, 
                                               const std::string& from_date,
                                               int days_ahead = 30);
    
    // Getters
    size_t getFestivalCount() const { return festivals_.size(); }
    size_t getCategoryCount() const { return categorySensitivity_.size(); }
    bool hasCalendarLoaded() const { return calendarLoaded_; }
    bool hasSensitivityLoaded() const { return sensitivityLoaded_; }

private:
    // Data storage
    std::vector<Festival> festivals_;
    std::map<std::string, CategorySensitivity> categorySensitivity_;
    
    // Configuration
    ProximityConfig proximityConfig_;
    double defaultMultiplier_;
    
    // State
    bool calendarLoaded_;
    bool sensitivityLoaded_;
    
    // Helper methods
    double calculateProximityFactor(int days_until_festival);
    double getCategorySensitivityMultiplier(const std::string& category);
    SensitivityLevel getCategorySensitivityLevel(const std::string& category);
    bool isCategoryInFestival(const Festival& festival, const std::string& category);
    std::string getDateWithOffset(const std::string& date, int days);
    
    // JSON parsing helpers
    bool parseFestivalCalendar(const std::string& jsonContent);
    bool parseCategorySensitivity(const std::string& jsonContent);
    SensitivityLevel sensitivityFromString(const std::string& level);
};

} // namespace TrendAnalysis
} // namespace ConsumerAI
