#include "preprocessing/SalesFeatureExtractor.h"
#include "utils/Logger.h"
#include <cmath>
#include <algorithm>
#include <numeric>
#include <sstream>
#include <iomanip>
#include <chrono>
#include <stdexcept>

namespace ConsumerAI {
namespace Preprocessing {

SalesFeatureExtractor::SalesFeatureExtractor() {
    LOG_INFO("SalesFeatureExtractor initialized");
}

SalesFeatureMatrix SalesFeatureExtractor::extractFeatures(
    const std::vector<fmcg::SalesRecord>& records,
    const fmcg::IndiaContextLoader& contextLoader) {
    
    if (records.empty()) {
        LOG_WARN("No records provided for feature extraction");
        return SalesFeatureMatrix{Eigen::MatrixXd(0, 0), {}, {}};
    }

    LOG_INFO("Extracting features from " + std::to_string(records.size()) + " records");
    
    // Clear previous state
    featureNames_.clear();
    featureIndexMap_.clear();
    tierEncoding_.clear();
    channelEncoding_.clear();
    climateEncoding_.clear();
    channelOneHotSize_ = 0;

    // Build encoding maps from records
    buildEncodingMaps(records, contextLoader);

    // Compute derived features that depend on the entire dataset
    auto daysSinceLastMap = computeDaysSinceLastPurchase(records);
    auto rollingAvgMap = computeRollingAverages(records);

    // Feature matrix: rows = records, cols = features
    size_t numFeatures = featureNames_.size();
    Eigen::MatrixXd featureMatrix(records.size(), numFeatures);

    // Price normalization: compute min/max for the dataset
    auto priceMinMax = std::minmax_element(
        records.begin(), records.end(),
        [](const fmcg::SalesRecord& a, const fmcg::SalesRecord& b) {
            return a.price < b.price;
        });
    double priceMin = priceMinMax.first->price;
    double priceMax = priceMinMax.second->price;
    double priceRange = (priceMax - priceMin == 0) ? 1.0 : (priceMax - priceMin);

    // Extract features for each record
    for (size_t i = 0; i < records.size(); ++i) {
        const auto& record = records[i];
        size_t colIdx = 0;

        // 1. log1p(units_sold)
        featureMatrix(i, colIdx++) = extractLogUnits(record.units_sold);

        // 2. normalized_price [0, 1]
        featureMatrix(i, colIdx++) = (record.price - priceMin) / priceRange;

        // 3. day_of_week (0-6)
        int dow = extractDayOfWeek(record.date);
        featureMatrix(i, colIdx++) = static_cast<double>(dow);

        // 4. month (1-12)
        int month = extractMonth(record.date);
        featureMatrix(i, colIdx++) = static_cast<double>(month);

        // 5. is_weekend (0 or 1)
        featureMatrix(i, colIdx++) = isWeekend(dow) ? 1.0 : 0.0;

        // 6. days_since_last_purchase (per SKU)
        double daysSinceLast = 0.0;
        if (daysSinceLastMap.find(record.sku_id) != daysSinceLastMap.end()) {
            const auto& skuHistory = daysSinceLastMap.at(record.sku_id);
            if (i < skuHistory.size()) {
                daysSinceLast = static_cast<double>(skuHistory[i].first);
            }
        }
        featureMatrix(i, colIdx++) = daysSinceLast;

        // 7. rolling_7day_avg
        featureMatrix(i, colIdx++) = rollingAvgMap[i].first;

        // 8. rolling_30day_avg
        featureMatrix(i, colIdx++) = rollingAvgMap[i].second;

        // 9. tier_encoded (one-hot: 4 columns)
        auto tierOnehot = oneHotEncode(record.region, tierEncoding_, tierOneHotSize_);
        for (double val : tierOnehot) {
            featureMatrix(i, colIdx++) = val;
        }

        // 10. channel_encoded (one-hot: variable columns)
        auto channelOnehot = oneHotEncode(record.channel, channelEncoding_, channelOneHotSize_);
        for (double val : channelOnehot) {
            featureMatrix(i, colIdx++) = val;
        }

        // 11. festival_proximity (days to nearest festival)
        int festivalDays = findFestivalProximity(record.date, record.region, contextLoader);
        featureMatrix(i, colIdx++) = static_cast<double>(festivalDays);

        // 12. climate_zone_encoded (one-hot: 4 columns)
        // Get climate zone from context loader by region/state
        fmcg::ClimateZone climate = contextLoader.getClimateZone(record.region);
        if (climateEncoding_.find(climate) != climateEncoding_.end()) {
            int climateIdx = climateEncoding_.at(climate);
            for (int j = 0; j < climateOneHotSize_; ++j) {
                featureMatrix(i, colIdx++) = (j == climateIdx) ? 1.0 : 0.0;
            }
        } else {
            // Unknown climate zone, set all to 0
            for (int j = 0; j < climateOneHotSize_; ++j) {
                featureMatrix(i, colIdx++) = 0.0;
            }
        }

        // 13. season (one-hot: 4 columns)
        std::string season = getSeasonForRegion(record.date, record.region);
        std::map<std::string, int> seasonMap = {
            {"spring", 0}, {"summer", 1}, {"monsoon", 2}, {"autumn", 3}, {"winter", 4}
        };
        // Treat spring as winter (3 seasons + winter)
        if (seasonMap.find(season) == seasonMap.end()) {
            season = "winter";
        }
        int seasonIdx = seasonMap[season];
        // Only 4 one-hot columns (summer, monsoon, autumn, winter), spring -> winter
        for (int j = 0; j < seasonOneHotSize_; ++j) {
            // Map: 1->0(summer), 2->1(monsoon), 3->2(autumn), 4/0->3(winter)
            int encodedIdx = (seasonIdx == 4 || seasonIdx == 0) ? 3 : (seasonIdx - 1);
            featureMatrix(i, colIdx++) = (j == encodedIdx) ? 1.0 : 0.0;
        }
    }

    LOG_INFO("Feature extraction complete: " + std::to_string(records.size()) + " records, " +
             std::to_string(numFeatures) + " features");

    return SalesFeatureMatrix{featureMatrix, featureNames_, featureIndexMap_};
}

int SalesFeatureExtractor::getFeatureIndex(const std::string& featureName) const {
    auto it = featureIndexMap_.find(featureName);
    return (it != featureIndexMap_.end()) ? it->second : -1;
}

double SalesFeatureExtractor::extractLogUnits(double units_sold) const {
    return std::log1p(std::max(0.0, units_sold));
}

int SalesFeatureExtractor::extractDayOfWeek(const std::string& date) const {
    // Parse ISO-8601 date: YYYY-MM-DD
    // Use Zeller's congruence to compute day of week
    try {
        int year = std::stoi(date.substr(0, 4));
        int month = std::stoi(date.substr(5, 2));
        int day = std::stoi(date.substr(8, 2));

        // Adjust month for Zeller's formula
        if (month < 3) {
            month += 12;
            year -= 1;
        }

        int q = day;
        int m = month;
        int k = year % 100;
        int j = year / 100;

        int h = (q + (13 * (m + 1)) / 5 + k + k / 4 + j / 4 - 2 * j) % 7;
        // Zeller gives: 0=Sat, 1=Sun, 2=Mon, ..., 6=Fri
        // Convert to: 0=Mon, 1=Tue, ..., 6=Sun
        return (h + 5) % 7;
    } catch (...) {
        LOG_WARN("Failed to parse date: " + date);
        return 0;
    }
}

int SalesFeatureExtractor::extractMonth(const std::string& date) const {
    try {
        return std::stoi(date.substr(5, 2));
    } catch (...) {
        LOG_WARN("Failed to parse month from date: " + date);
        return 1;
    }
}

int SalesFeatureExtractor::extractYear(const std::string& date) const {
    try {
        return std::stoi(date.substr(0, 4));
    } catch (...) {
        LOG_WARN("Failed to parse year from date: " + date);
        return 2024;
    }
}

bool SalesFeatureExtractor::isWeekend(int day_of_week) const {
    // 5 = Saturday, 6 = Sunday (in 0-6 Monday-based indexing)
    return day_of_week == 5 || day_of_week == 6;
}

std::map<std::string, std::vector<std::pair<int, std::string>>>
SalesFeatureExtractor::computeDaysSinceLastPurchase(
    const std::vector<fmcg::SalesRecord>& records) const {
    
    // Group records by SKU and sort by date
    std::map<std::string, std::vector<std::pair<std::string, size_t>>> skuDateIndex;
    for (size_t i = 0; i < records.size(); ++i) {
        skuDateIndex[records[i].sku_id].push_back({records[i].date, i});
    }

    // For each SKU, sort by date and compute days since last
    std::map<std::string, std::vector<std::pair<int, std::string>>> result;
    for (auto& [sku, dateIndices] : skuDateIndex) {
        std::sort(dateIndices.begin(), dateIndices.end());
        
        std::vector<std::pair<int, std::string>> daysSinceList;
        for (size_t i = 0; i < dateIndices.size(); ++i) {
            int daysSince = 0;
            if (i > 0) {
                // Compute difference in days between consecutive dates
                const std::string& currentDate = dateIndices[i].first;
                const std::string& prevDate = dateIndices[i - 1].first;
                
                // Simple date difference: YYYY-MM-DD format
                try {
                    int currYear = std::stoi(currentDate.substr(0, 4));
                    int currMonth = std::stoi(currentDate.substr(5, 2));
                    int currDay = std::stoi(currentDate.substr(8, 2));
                    
                    int prevYear = std::stoi(prevDate.substr(0, 4));
                    int prevMonth = std::stoi(prevDate.substr(5, 2));
                    int prevDay = std::stoi(prevDate.substr(8, 2));
                    
                    // Rough approximation: days between dates
                    daysSince = (currYear - prevYear) * 365 + 
                               (currMonth - prevMonth) * 30 + 
                               (currDay - prevDay);
                } catch (...) {
                    daysSince = 0;
                }
            }
            daysSinceList.push_back({daysSince, dateIndices[i].first});
        }
        result[sku] = daysSinceList;
    }

    return result;
}

std::vector<std::pair<double, double>>
SalesFeatureExtractor::computeRollingAverages(
    const std::vector<fmcg::SalesRecord>& records) const {
    
    std::vector<std::pair<double, double>> result;
    result.reserve(records.size());

    // For each record, compute rolling averages over 7 and 30 day windows
    for (size_t i = 0; i < records.size(); ++i) {
        const auto& currentRecord = records[i];
        
        // Simple approach: look at nearby records in the same region
        double sum7 = 0.0, count7 = 0.0;
        double sum30 = 0.0, count30 = 0.0;

        for (size_t j = 0; j < records.size(); ++j) {
            if (records[j].region != currentRecord.region) continue;

            try {
                int currYear = std::stoi(currentRecord.date.substr(0, 4));
                int currMonth = std::stoi(currentRecord.date.substr(5, 2));
                int currDay = std::stoi(currentRecord.date.substr(8, 2));
                
                int otherYear = std::stoi(records[j].date.substr(0, 4));
                int otherMonth = std::stoi(records[j].date.substr(5, 2));
                int otherDay = std::stoi(records[j].date.substr(8, 2));
                
                int dayDiff = (currYear - otherYear) * 365 + 
                             (currMonth - otherMonth) * 30 + 
                             (currDay - otherDay);

                if (dayDiff >= 0 && dayDiff <= 7) {
                    sum7 += records[j].units_sold;
                    count7 += 1.0;
                }
                if (dayDiff >= 0 && dayDiff <= 30) {
                    sum30 += records[j].units_sold;
                    count30 += 1.0;
                }
            } catch (...) {
                // Skip on parsing error
            }
        }

        double avg7 = (count7 > 0) ? (sum7 / count7) : 0.0;
        double avg30 = (count30 > 0) ? (sum30 / count30) : 0.0;

        result.push_back({avg7, avg30});
    }

    return result;
}

int SalesFeatureExtractor::findFestivalProximity(
    const std::string& date,
    const std::string& region,
    const fmcg::IndiaContextLoader& contextLoader) const {
    
    // Get festivals within a reasonable window (e.g., ±30 days)
    std::string startDate, endDate;
    try {
        int year = std::stoi(date.substr(0, 4));
        int month = std::stoi(date.substr(5, 2));
        int day = std::stoi(date.substr(8, 2));

        // Create start date: 30 days before
        int startMonth = month, startDay = day - 30, startYear = year;
        if (startDay < 1) {
            startDay += 30;
            startMonth -= 1;
            if (startMonth < 1) {
                startMonth = 12;
                startYear -= 1;
            }
        }

        // Create end date: 30 days after
        int endMonth = month, endDay = day + 30, endYear = year;
        if (endDay > 31) {
            endDay -= 31;
            endMonth += 1;
            if (endMonth > 12) {
                endMonth = 1;
                endYear += 1;
            }
        }

        std::stringstream ss;
        ss << startYear << "-" << std::setfill('0') << std::setw(2) << startMonth << "-"
           << std::setfill('0') << std::setw(2) << startDay;
        startDate = ss.str();

        ss.str("");
        ss << endYear << "-" << std::setfill('0') << std::setw(2) << endMonth << "-"
           << std::setfill('0') << std::setw(2) << endDay;
        endDate = ss.str();

        auto festivals = contextLoader.getFestivalsForRegion(region, startDate, endDate);
        
        if (festivals.empty()) {
            return 365; // No festival within 30 days, return large number
        }

        // Find closest festival
        int minDays = 365;
        for (const auto* festival : festivals) {
            int festYear = std::stoi(festival->date.substr(0, 4));
            int festMonth = std::stoi(festival->date.substr(5, 2));
            int festDay = std::stoi(festival->date.substr(8, 2));

            int dayDiff = (festYear - year) * 365 + 
                         (festMonth - month) * 30 + 
                         (festDay - day);

            if (std::abs(dayDiff) < std::abs(minDays)) {
                minDays = dayDiff;
            }
        }

        return minDays;
    } catch (...) {
        LOG_WARN("Failed to compute festival proximity for date: " + date);
        return 0;
    }
}

std::string SalesFeatureExtractor::getSeasonForRegion(
    const std::string& date,
    const std::string& region) const {
    
    try {
        int month = std::stoi(date.substr(5, 2));
        
        // India's seasons (generalized):
        // Winter: Dec, Jan, Feb
        // Summer: Mar, Apr, May
        // Monsoon: Jun, Jul, Aug, Sep
        // Autumn: Oct, Nov
        
        if (month >= 12 || month <= 2) {
            return "winter";
        } else if (month >= 3 && month <= 5) {
            return "summer";
        } else if (month >= 6 && month <= 9) {
            return "monsoon";
        } else {
            return "autumn";
        }
    } catch (...) {
        LOG_WARN("Failed to determine season for date: " + date);
        return "winter";
    }
}

std::vector<double> SalesFeatureExtractor::oneHotEncode(
    const std::string& category,
    const std::map<std::string, int>& categoryMap,
    int oneHotSize) const {
    
    std::vector<double> encoded(oneHotSize, 0.0);
    
    if (categoryMap.find(category) != categoryMap.end()) {
        int idx = categoryMap.at(category);
        if (idx >= 0 && idx < oneHotSize) {
            encoded[idx] = 1.0;
        }
    }
    
    return encoded;
}

void SalesFeatureExtractor::buildEncodingMaps(
    const std::vector<fmcg::SalesRecord>& records,
    const fmcg::IndiaContextLoader& contextLoader) {
    
    // Collect unique regions, channels, and climate zones
    std::set<std::string> uniqueRegions, uniqueChannels;
    std::set<fmcg::ClimateZone> uniqueClimateZones;

    for (const auto& record : records) {
        uniqueRegions.insert(record.region);
        uniqueChannels.insert(record.channel);
        
        fmcg::ClimateZone zone = contextLoader.getClimateZone(record.region);
        uniqueClimateZones.insert(zone);
    }

    // Build tier encoding: tier1, tier2, tier3, rural
    tierEncoding_ = {{"tier1", 0}, {"tier2", 1}, {"tier3", 2}, {"rural", 3}};
    featureNames_.push_back("log1p_units_sold");
    featureNames_.push_back("normalized_price");
    featureNames_.push_back("day_of_week");
    featureNames_.push_back("month");
    featureNames_.push_back("is_weekend");
    featureNames_.push_back("days_since_last_purchase");
    featureNames_.push_back("rolling_7day_avg");
    featureNames_.push_back("rolling_30day_avg");

    // Tier one-hot
    for (int i = 0; i < tierOneHotSize_; ++i) {
        std::string tierNames[] = {"tier1", "tier2", "tier3", "rural"};
        featureNames_.push_back("tier_" + tierNames[i]);
    }

    // Build channel encoding
    channelOneHotSize_ = static_cast<int>(uniqueChannels.size());
    int channelIdx = 0;
    for (const auto& channel : uniqueChannels) {
        channelEncoding_[channel] = channelIdx++;
    }

    // Channel one-hot
    for (const auto& [channel, idx] : channelEncoding_) {
        featureNames_.push_back("channel_" + channel);
    }

    // Festival proximity
    featureNames_.push_back("festival_proximity");

    // Climate zone one-hot
    climateEncoding_[fmcg::ClimateZone::Humid] = 0;
    climateEncoding_[fmcg::ClimateZone::Dry] = 1;
    climateEncoding_[fmcg::ClimateZone::Coastal] = 2;
    climateEncoding_[fmcg::ClimateZone::Highland] = 3;

    std::string climateNames[] = {"climate_humid", "climate_dry", "climate_coastal", "climate_highland"};
    for (const auto& name : climateNames) {
        featureNames_.push_back(name);
    }

    // Season one-hot
    std::string seasonNames[] = {"season_summer", "season_monsoon", "season_autumn", "season_winter"};
    for (const auto& name : seasonNames) {
        featureNames_.push_back(name);
    }

    // Build feature index map
    for (size_t i = 0; i < featureNames_.size(); ++i) {
        featureIndexMap_[featureNames_[i]] = static_cast<int>(i);
    }

    LOG_INFO("Built encoding maps: " + std::to_string(uniqueRegions.size()) + " regions, " +
             std::to_string(uniqueChannels.size()) + " channels, " +
             std::to_string(uniqueClimateZones.size()) + " climate zones");
}

} // namespace Preprocessing
} // namespace ConsumerAI
