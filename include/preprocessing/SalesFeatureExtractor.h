#pragma once

/**
 * @file SalesFeatureExtractor.h
 * @brief Extracts and engineered features from SalesRecord vectors into Eigen matrices.
 *
 * Produces a dense feature matrix with both numerical and one-hot encoded categorical features.
 * Features include temporal (day_of_week, month, season), geographical (region, climate, tier),
 * channel, festival proximity, and rolling window statistics.
 */

#include <vector>
#include <string>
#include <map>
#include <unordered_map>
#include <Eigen/Dense>
#include "../fmcg_intel/data_loader.h"
#include "../fmcg_intel/india_context.h"

namespace ConsumerAI {
namespace Preprocessing {

/**
 * @brief Feature extraction result containing both the matrix and feature metadata.
 */
struct SalesFeatureMatrix {
    Eigen::MatrixXd matrix;                    // rows = records, cols = features
    std::vector<std::string> featureNames;     // names for each column
    std::map<std::string, int> featureIndices; // map of feature_name -> column_index
    
    size_t numRecords() const { return matrix.rows(); }
    size_t numFeatures() const { return matrix.cols(); }
};

/**
 * @brief Extracts engineered features from sales records for ML models.
 *
 * Feature categories:
 * - Numerical: log1p(units_sold), normalized_price, is_weekend, days_since_last_purchase,
 *              rolling_7day_avg, rolling_30day_avg, festival_proximity
 * - Temporal: day_of_week (0-6), month (1-12), season (one-hot: 4 cols)
 * - Categorical (one-hot): tier (4 cols), channel (variable), climate_zone (4 cols)
 *
 * Total features: ~35-40 depending on number of unique channels.
 */
class SalesFeatureExtractor {
public:
    SalesFeatureExtractor();
    ~SalesFeatureExtractor() = default;

    /**
     * @brief Extract features from sales records.
     * 
     * @param records Vector of SalesRecord objects (should be sorted by date)
     * @param contextLoader IndiaContextLoader for festival, climate, and tier data
     * @return SalesFeatureMatrix containing feature matrix and metadata
     */
    SalesFeatureMatrix extractFeatures(
        const std::vector<fmcg::SalesRecord>& records,
        const fmcg::IndiaContextLoader& contextLoader);

    /**
     * @brief Get the list of all feature names in extraction order.
     * @return Vector of feature names
     */
    const std::vector<std::string>& getFeatureNames() const { return featureNames_; }

    /**
     * @brief Get index of a specific feature by name.
     * @param featureName Name of the feature
     * @return Index in the feature matrix, or -1 if not found
     */
    int getFeatureIndex(const std::string& featureName) const;

private:
    std::vector<std::string> featureNames_;
    std::unordered_map<std::string, int> featureIndexMap_;
    
    // Encoding mappings
    std::map<std::string, int> tierEncoding_;        // tier -> one-hot index
    std::map<std::string, int> channelEncoding_;     // channel -> one-hot index
    std::map<fmcg::ClimateZone, int> climateEncoding_; // zone -> one-hot index
    
    int tierOneHotSize_ = 4;      // tier1, tier2, tier3, rural
    int climateOneHotSize_ = 4;   // Humid, Dry, Coastal, Highland
    int seasonOneHotSize_ = 4;    // summer, monsoon, autumn, winter
    int channelOneHotSize_ = 0;   // determined dynamically

    // Feature extraction helpers
    double extractLogUnits(double units_sold) const;
    double normalizePrice(const std::vector<fmcg::SalesRecord>& records, 
                         size_t record_idx) const;
    int extractDayOfWeek(const std::string& date) const;
    int extractMonth(const std::string& date) const;
    int extractYear(const std::string& date) const;
    bool isWeekend(int day_of_week) const;
    
    /**
     * @brief Compute days since last purchase for each SKU.
     * Returns map: sku_id -> list of (days_since_last, last_date)
     */
    std::map<std::string, std::vector<std::pair<int, std::string>>> 
    computeDaysSinceLastPurchase(const std::vector<fmcg::SalesRecord>& records) const;
    
    /**
     * @brief Compute rolling averages (7-day and 30-day) for each record.
     * Returns vector of pairs: (rolling_7day_avg, rolling_30day_avg)
     */
    std::vector<std::pair<double, double>> 
    computeRollingAverages(const std::vector<fmcg::SalesRecord>& records) const;
    
    /**
     * @brief Find closest festival to a given date in a region.
     * @return Days to nearest festival (negative if before, positive if after)
     */
    int findFestivalProximity(const std::string& date,
                              const std::string& region,
                              const fmcg::IndiaContextLoader& contextLoader) const;
    
    /**
     * @brief Convert date string (YYYY-MM-DD) to season for a given region.
     * Regions in India have different monsoon timings.
     * @return "spring", "summer", "monsoon", "autumn", "winter"
     */
    std::string getSeasonForRegion(const std::string& date,
                                   const std::string& region) const;
    
    /**
     * @brief Encode a categorical value into one-hot vector.
     * @param category The category value
     * @param categoryMap Map of category -> index
     * @param oneHotSize Total size of the one-hot vector
     * @return Vector of one-hot encoded values (0 or 1)
     */
    std::vector<double> oneHotEncode(const std::string& category,
                                     const std::map<std::string, int>& categoryMap,
                                     int oneHotSize) const;
    
    /**
     * @brief Build encoding maps from the given records.
     * Called once during extraction to map categories to indices.
     */
    void buildEncodingMaps(const std::vector<fmcg::SalesRecord>& records,
                          const fmcg::IndiaContextLoader& contextLoader);
    
    /**
     * @brief Append feature names for a given category to the feature list.
     */
    void appendFeatureNames(const std::string& prefix, 
                           const std::map<std::string, int>& categoryMap);
};

} // namespace Preprocessing
} // namespace ConsumerAI
