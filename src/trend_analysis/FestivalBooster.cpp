#include "trend_analysis/FestivalBooster.h"
#include "utils/Logger.h"
#include <nlohmann/json.hpp>
#include <fstream>
#include <sstream>
#include <cmath>
#include <algorithm>

using json = nlohmann::json;

namespace ConsumerAI {
namespace TrendAnalysis {

FestivalBooster::FestivalBooster() 
    : defaultMultiplier_(1.0), calendarLoaded_(false), sensitivityLoaded_(false) {
    LOG_INFO("FestivalBooster initialized");
}

FestivalBooster::~FestivalBooster() {
    LOG_INFO("FestivalBooster destroyed");
}

void FestivalBooster::setProximityConfig(const ProximityConfig& config) {
    proximityConfig_ = config;
    LOG_INFO("Proximity config updated - full_boost: " + std::to_string(config.full_boost_days) +
             ", decay_start: " + std::to_string(config.decay_start_days));
}

bool FestivalBooster::loadCalendar(const std::string& path) {
    LOG_INFO("Loading festival calendar from: " + path);
    
    std::ifstream file(path);
    if (!file.is_open()) {
        LOG_ERROR("Failed to open festival calendar: " + path);
        return false;
    }
    
    std::stringstream buffer;
    buffer << file.rdbuf();
    file.close();
    
    if (!parseFestivalCalendar(buffer.str())) {
        LOG_ERROR("Failed to parse festival calendar");
        return false;
    }
    
    calendarLoaded_ = true;
    LOG_INFO("Festival calendar loaded with " + std::to_string(festivals_.size()) + " festivals");
    return true;
}

bool FestivalBooster::loadCategorySensitivity(const std::string& path) {
    LOG_INFO("Loading category sensitivity from: " + path);
    
    std::ifstream file(path);
    if (!file.is_open()) {
        LOG_ERROR("Failed to open category sensitivity: " + path);
        return false;
    }
    
    std::stringstream buffer;
    buffer << file.rdbuf();
    file.close();
    
    if (!parseCategorySensitivity(buffer.str())) {
        LOG_ERROR("Failed to parse category sensitivity");
        return false;
    }
    
    sensitivityLoaded_ = true;
    LOG_INFO("Category sensitivity loaded with " + std::to_string(categorySensitivity_.size()) + " categories");
    return true;
}

double FestivalBooster::getFestivalMultiplier(const std::string& region,
                                             const std::string& date,
                                             const std::string& sku_category) {
    if (!calendarLoaded_) {
        LOG_WARNING("Festival calendar not loaded, returning default multiplier");
        return defaultMultiplier_;
    }
    
    double maxMultiplier = defaultMultiplier_;
    
    // Check each festival
    for (const auto& festival : festivals_) {
        // Check region match (festival region = "all" means national, otherwise must match)
        if (festival.region != "all" && festival.region != region) {
            continue;
        }
        
        // Calculate days until festival
        int daysUntil = daysBetween(date, festival.date);
        int absDays = std::abs(daysUntil);
        
        // Check if within decay range
        if (absDays > proximityConfig_.decay_start_days) {
            continue; // Too far from festival
        }
        
        // Check if category is affected by this festival
        if (!isCategoryInFestival(festival, sku_category)) {
            continue;
        }
        
        // Calculate proximity factor (1.0 = full boost, decaying linearly)
        double proximityFactor = calculateProximityFactor(absDays);
        
        // Get category sensitivity multiplier
        double categoryMultiplier = getCategorySensitivityMultiplier(sku_category);
        
        // Calculate final multiplier for this festival
        double festivalMultiplier = 1.0 + (festival.impact_score * categoryMultiplier * proximityFactor);
        
        // Take the maximum multiplier (most impactful festival wins)
        if (festivalMultiplier > maxMultiplier) {
            maxMultiplier = festivalMultiplier;
        }
    }
    
    LOG_DEBUG("Multiplier for " + region + "/" + sku_category + " on " + date + ": " + 
              std::to_string(maxMultiplier));
    
    return maxMultiplier;
}

std::vector<double> FestivalBooster::applyToForecast(const std::vector<double>& forecast_units,
                                                    const std::string& region,
                                                    const std::string& sku_category,
                                                    const std::string& start_date) {
    LOG_INFO("Applying festival boost to forecast of " + std::to_string(forecast_units.size()) + " days");
    
    std::vector<double> adjustedForecast;
    adjustedForecast.reserve(forecast_units.size());
    
    for (size_t i = 0; i < forecast_units.size(); ++i) {
        // Calculate date for this forecast unit
        std::string currentDate = getDateWithOffset(start_date, static_cast<int>(i));
        
        // Get multiplier for this date
        double multiplier = getFestivalMultiplier(region, currentDate, sku_category);
        
        // Apply multiplier
        adjustedForecast.push_back(forecast_units[i] * multiplier);
    }
    
    LOG_INFO("Festival boost applied, forecast adjusted");
    return adjustedForecast;
}

int FestivalBooster::daysBetween(const std::string& date1, const std::string& date2) {
    // Parse dates (format: YYYY-MM-DD)
    int year1, month1, day1;
    int year2, month2, day2;
    
    sscanf(date1.c_str(), "%d-%d-%d", &year1, &month1, &day1);
    sscanf(date2.c_str(), "%d-%d-%d", &year2, &month2, &day2);
    
    // Simple day count (approximation, good enough for festival proximity)
    // Using days since epoch approximation
    auto daysSinceEpoch = [](int y, int m, int d) -> long {
        // Simple algorithm: not accounting for leap years perfectly, but sufficient
        long days = y * 365 + (y / 4) - (y / 100) + (y / 400);
        days += (m * 30) + d; // Approximation
        return days;
    };
    
    long days1 = daysSinceEpoch(year1, month1, day1);
    long days2 = daysSinceEpoch(year2, month2, day2);
    
    return static_cast<int>(days2 - days1);
}

bool FestivalBooster::isFestivalPeriod(const std::string& region, const std::string& date) {
    for (const auto& festival : festivals_) {
        if (festival.region != "all" && festival.region != region) {
            continue;
        }
        
        int daysUntil = daysBetween(date, festival.date);
        if (std::abs(daysUntil) <= proximityConfig_.decay_start_days) {
            return true;
        }
    }
    return false;
}

std::vector<Festival> FestivalBooster::getUpcomingFestivals(const std::string& region,
                                                           const std::string& from_date,
                                                           int days_ahead) {
    std::vector<Festival> upcoming;
    
    for (const auto& festival : festivals_) {
        if (festival.region != "all" && festival.region != region) {
            continue;
        }
        
        int daysUntil = daysBetween(from_date, festival.date);
        if (daysUntil >= 0 && daysUntil <= days_ahead) {
            upcoming.push_back(festival);
        }
    }
    
    // Sort by date
    std::sort(upcoming.begin(), upcoming.end(),
              [this, &from_date](const Festival& a, const Festival& b) {
                  return daysBetween(from_date, a.date) < daysBetween(from_date, b.date);
              });
    
    return upcoming;
}

double FestivalBooster::calculateProximityFactor(int days_until_festival) {
    int absDays = std::abs(days_until_festival);
    
    // Full boost within ±full_boost_days
    if (absDays <= proximityConfig_.full_boost_days) {
        return 1.0;
    }
    
    // Linear decay between full_boost_days and decay_start_days
    if (absDays <= proximityConfig_.decay_start_days) {
        int decayRange = proximityConfig_.decay_start_days - proximityConfig_.full_boost_days;
        int daysIntoDecay = absDays - proximityConfig_.full_boost_days;
        double decayFactor = 1.0 - (static_cast<double>(daysIntoDecay) / decayRange);
        return std::max(0.0, decayFactor);
    }
    
    // Beyond decay range
    return 0.0;
}

double FestivalBooster::getCategorySensitivityMultiplier(const std::string& category) {
    if (!sensitivityLoaded_) {
        return 1.0; // Default multiplier
    }
    
    auto it = categorySensitivity_.find(category);
    if (it != categorySensitivity_.end()) {
        return it->second.base_multiplier;
    }
    
    // Default based on sensitivity level
    SensitivityLevel level = getCategorySensitivityLevel(category);
    switch (level) {
        case SensitivityLevel::VERY_HIGH: return 2.5;
        case SensitivityLevel::HIGH: return 1.8;
        case SensitivityLevel::MEDIUM: return 1.3;
        case SensitivityLevel::LOW: return 1.1;
        default: return 1.0;
    }
}

SensitivityLevel FestivalBooster::getCategorySensitivityLevel(const std::string& category) {
    if (!sensitivityLoaded_) {
        return SensitivityLevel::NONE;
    }
    
    auto it = categorySensitivity_.find(category);
    if (it != categorySensitivity_.end()) {
        return it->second.level;
    }
    
    return SensitivityLevel::NONE;
}

bool FestivalBooster::isCategoryInFestival(const Festival& festival, const std::string& category) {
    // Check high impact categories
    if (std::find(festival.high_impact_categories.begin(), 
                  festival.high_impact_categories.end(), category) != 
        festival.high_impact_categories.end()) {
        return true;
    }
    
    // Check medium impact categories
    if (std::find(festival.medium_impact_categories.begin(), 
                  festival.medium_impact_categories.end(), category) != 
        festival.medium_impact_categories.end()) {
        return true;
    }
    
    // Check low impact categories
    if (std::find(festival.low_impact_categories.begin(), 
                  festival.low_impact_categories.end(), category) != 
        festival.low_impact_categories.end()) {
        return true;
    }
    
    return false;
}

std::string FestivalBooster::getDateWithOffset(const std::string& date, int days) {
    // Parse date
    int year, month, day;
    sscanf(date.c_str(), "%d-%d-%d", &year, &month, &day);
    
    // Simple date arithmetic (approximation)
    day += days;
    
    // Handle month overflow (simplified)
    while (day > 30) {
        day -= 30;
        month++;
        if (month > 12) {
            month = 1;
            year++;
        }
    }
    
    while (day < 1) {
        day += 30;
        month--;
        if (month < 1) {
            month = 12;
            year--;
        }
    }
    
    // Format back to string
    char buffer[11];
    snprintf(buffer, sizeof(buffer), "%04d-%02d-%02d", year, month, day);
    return std::string(buffer);
}

bool FestivalBooster::parseFestivalCalendar(const std::string& jsonContent) {
    try {
        json j = json::parse(jsonContent);
        
        if (!j.is_array()) {
            LOG_ERROR("Festival calendar JSON should be an array");
            return false;
        }
        
        festivals_.clear();
        
        for (const auto& item : j) {
            Festival festival;
            festival.name = item.value("name", "");
            festival.region = item.value("region", "all");
            festival.date = item.value("date", "");
            festival.impact_score = item.value("impact_score", 0.0);
            
            // Parse category lists
            if (item.contains("high_impact_categories")) {
                for (const auto& cat : item["high_impact_categories"]) {
                    festival.high_impact_categories.push_back(cat.get<std::string>());
                }
            }
            
            if (item.contains("medium_impact_categories")) {
                for (const auto& cat : item["medium_impact_categories"]) {
                    festival.medium_impact_categories.push_back(cat.get<std::string>());
                }
            }
            
            if (item.contains("low_impact_categories")) {
                for (const auto& cat : item["low_impact_categories"]) {
                    festival.low_impact_categories.push_back(cat.get<std::string>());
                }
            }
            
            festivals_.push_back(festival);
        }
        
        return true;
        
    } catch (const std::exception& e) {
        LOG_ERROR("JSON parsing error: " + std::string(e.what()));
        return false;
    }
}

bool FestivalBooster::parseCategorySensitivity(const std::string& jsonContent) {
    try {
        json j = json::parse(jsonContent);
        
        if (!j.is_array()) {
            LOG_ERROR("Category sensitivity JSON should be an array");
            return false;
        }
        
        categorySensitivity_.clear();
        
        for (const auto& item : j) {
            CategorySensitivity sensitivity;
            sensitivity.category = item.value("category", "");
            sensitivity.level = sensitivityFromString(item.value("level", "none"));
            sensitivity.base_multiplier = item.value("base_multiplier", 1.0);
            
            categorySensitivity_[sensitivity.category] = sensitivity;
        }
        
        return true;
        
    } catch (const std::exception& e) {
        LOG_ERROR("JSON parsing error: " + std::string(e.what()));
        return false;
    }
}

SensitivityLevel FestivalBooster::sensitivityFromString(const std::string& level) {
    if (level == "very_high") return SensitivityLevel::VERY_HIGH;
    if (level == "high") return SensitivityLevel::HIGH;
    if (level == "medium") return SensitivityLevel::MEDIUM;
    if (level == "low") return SensitivityLevel::LOW;
    return SensitivityLevel::NONE;
}

} // namespace TrendAnalysis
} // namespace ConsumerAI
