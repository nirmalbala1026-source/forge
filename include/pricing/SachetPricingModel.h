#pragma once

#include <string>
#include <vector>
#include <map>
#include "../recommendation/InnovationEngine.h"

namespace ConsumerAI {
namespace Pricing {

// Rural affordability data
struct AffordabilityData {
    std::string state;
    std::string district;
    double median_hh_income;      // Monthly median household income in INR
    double avg_transaction_size;  // Average transaction size in INR
    double affordability_index;   // Derived metric
    
    AffordabilityData() : median_hh_income(0.0), avg_transaction_size(0.0), affordability_index(0.0) {}
};

// Price elasticity data
struct PriceElasticity {
    std::string category;
    std::string tier;             // economy, mid, premium
    double elasticity_coefficient; // Negative value (e.g., -1.5 means 10% price increase = 15% demand decrease)
    double base_price;            // Reference base price for the category
    
    PriceElasticity() : elasticity_coefficient(0.0), base_price(0.0) {}
};

// Optimal price point result
struct PricePoint {
    double mrp;                           // Maximum Retail Price in INR
    double pack_size_ml_or_g;            // Pack size in ml (liquids) or grams (solids)
    double expected_units_per_hh_per_month; // Expected units per household per month
    double volume_optimization_score;     // Volume × margin score
    double margin_percentage;             // Margin as percentage
    std::string tier;                     // economy, mid, premium
    
    PricePoint() : mrp(0.0), pack_size_ml_or_g(0.0), expected_units_per_hh_per_month(0.0),
                   volume_optimization_score(0.0), margin_percentage(0.0) {}
};

// Sachet specification
struct SachetSpec {
    double price_inr;           // Recommended price in INR
    double pack_size;           // Pack size (ml or g)
    std::string pack_type;      // sachet, mini_pack, trial_pack
    std::string rationale;      // Why this recommendation
    double affordability_score; // How affordable this is (0-1)
    double expected_uptake;   // Expected market uptake percentage
    
    SachetSpec() : price_inr(0.0), pack_size(0.0), affordability_score(0.0), expected_uptake(0.0) {}
};

// Tier configuration
struct TierConfig {
    std::string tier_name;
    double max_affordability_pct;  // Max % of monthly income (e.g., 0.05 = 5%)
    double min_margin_pct;         // Minimum margin required
    double target_margin_pct;      // Target margin
    double max_pack_size;          // Maximum pack size for tier
    double min_pack_size;          // Minimum pack size for tier
    
    TierConfig() : max_affordability_pct(0.05), min_margin_pct(0.10), target_margin_pct(0.25),
                   max_pack_size(500.0), min_pack_size(5.0) {}
};

class SachetPricingModel {
public:
    SachetPricingModel();
    ~SachetPricingModel();
    
    // Data loading
    bool loadAffordabilityData(const std::string& csvPath);
    bool loadPriceElasticity(const std::string& csvPath);
    void setTierConfig(const std::string& tier, const TierConfig& config);
    
    // Core computation
    PricePoint computeOptimalPricePoint(const std::string& sku_category,
                                       const std::string& target_tier,
                                       const std::string& target_state);
    
    // Sachet recommendation
    SachetSpec getSachetRecommendation(const Recommendation::ProductIdea& product_idea);
    
    // Utility methods
    double getAffordabilityCeiling(const std::string& state, const std::string& tier);
    double calculateDeltaDemand(double elasticity, double delta_price, double base_price);
    double calculateVolumeMarginScore(double volume, double price, double margin_pct);
    double getElasticityCoefficient(const std::string& category, const std::string& tier);
    
    // State-wise data access
    std::vector<std::string> getAvailableStates() const;
    std::vector<std::string> getDistrictsForState(const std::string& state) const;
    AffordabilityData getAffordabilityData(const std::string& state, const std::string& district = "");
    
    // Getters
    bool hasAffordabilityData() const { return affordabilityLoaded_; }
    bool hasElasticityData() const { return elasticityLoaded_; }
    size_t getAffordabilityRecordCount() const { return affordabilityData_.size(); }
    size_t getElasticityRecordCount() const { return elasticityData_.size(); }

private:
    // Data storage
    std::vector<AffordabilityData> affordabilityData_;
    std::map<std::string, PriceElasticity> elasticityData_; // key: "category|tier"
    std::map<std::string, TierConfig> tierConfigs_;
    
    // State-district mapping for quick lookup
    std::map<std::string, std::vector<std::string>> stateDistrictMap_;
    std::map<std::string, AffordabilityData> stateAggregatedData_;
    
    // State flags
    bool affordabilityLoaded_;
    bool elasticityLoaded_;
    
    // Default tier configs
    void initializeDefaultTierConfigs();
    
    // Helper methods
    double computeMedianIncomeForState(const std::string& state);
    double computeAvgTransactionSizeForState(const std::string& state);
    std::string makeElasticityKey(const std::string& category, const std::string& tier);
    double determineOptimalPackSize(const std::string& category, const std::string& tier, double target_price);
    double calculateExpectedDemand(double base_demand, double elasticity, double price_ratio);
    double estimateBaseDemand(const std::string& category, const std::string& state);
    std::string determinePackType(double pack_size, double price);
};

} // namespace Pricing
} // namespace ConsumerAI
