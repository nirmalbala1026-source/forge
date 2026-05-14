#include "pricing/SachetPricingModel.h"
#include "utils/Logger.h"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cmath>
#include <numeric>

namespace ConsumerAI {
namespace Pricing {

SachetPricingModel::SachetPricingModel()
    : affordabilityLoaded_(false), elasticityLoaded_(false) {
    initializeDefaultTierConfigs();
    LOG_INFO("SachetPricingModel initialized");
}

SachetPricingModel::~SachetPricingModel() {
    LOG_INFO("SachetPricingModel destroyed");
}

void SachetPricingModel::initializeDefaultTierConfigs() {
    // Economy tier - highly price sensitive
    TierConfig economy;
    economy.tier_name = "economy";
    economy.max_affordability_pct = 0.03;  // 3% of monthly income
    economy.min_margin_pct = 0.15;
    economy.target_margin_pct = 0.20;
    economy.min_pack_size = 5.0;   // 5ml/g sachets
    economy.max_pack_size = 50.0;  // Small packs
    tierConfigs_["economy"] = economy;
    
    // Mid tier - balanced
    TierConfig mid;
    mid.tier_name = "mid";
    mid.max_affordability_pct = 0.05;  // 5% of monthly income
    mid.min_margin_pct = 0.20;
    mid.target_margin_pct = 0.30;
    mid.min_pack_size = 50.0;
    mid.max_pack_size = 200.0;
    tierConfigs_["mid"] = mid;
    
    // Premium tier - less price sensitive
    TierConfig premium;
    premium.tier_name = "premium";
    premium.max_affordability_pct = 0.10;  // 10% of monthly income
    premium.min_margin_pct = 0.25;
    premium.target_margin_pct = 0.40;
    premium.min_pack_size = 100.0;
    premium.max_pack_size = 500.0;
    tierConfigs_["premium"] = premium;
    
    LOG_INFO("Default tier configurations initialized");
}

void SachetPricingModel::setTierConfig(const std::string& tier, const TierConfig& config) {
    tierConfigs_[tier] = config;
    LOG_INFO("Tier configuration updated for: " + tier);
}

bool SachetPricingModel::loadAffordabilityData(const std::string& csvPath) {
    LOG_INFO("Loading affordability data from: " + csvPath);
    
    std::ifstream file(csvPath);
    if (!file.is_open()) {
        LOG_ERROR("Failed to open affordability data: " + csvPath);
        return false;
    }
    
    affordabilityData_.clear();
    stateDistrictMap_.clear();
    stateAggregatedData_.clear();
    
    std::string line;
    bool header = true;
    int lineNum = 0;
    
    while (std::getline(file, line)) {
        lineNum++;
        
        if (header) {
            header = false;
            continue;
        }
        
        if (line.empty()) continue;
        
        std::stringstream ss(line);
        std::string state, district, incomeStr, transactionStr;
        
        std::getline(ss, state, ',');
        std::getline(ss, district, ',');
        std::getline(ss, incomeStr, ',');
        std::getline(ss, transactionStr, ',');
        
        // Trim whitespace
        auto trim = [](std::string& s) {
            size_t start = s.find_first_not_of(" \t\r\n");
            if (start == std::string::npos) {
                s = "";
                return;
            }
            size_t end = s.find_last_not_of(" \t\r\n");
            s = s.substr(start, end - start + 1);
        };
        
        trim(state);
        trim(district);
        trim(incomeStr);
        trim(transactionStr);
        
        if (state.empty() || district.empty()) continue;
        
        AffordabilityData data;
        data.state = state;
        data.district = district;
        
        try {
            data.median_hh_income = std::stod(incomeStr);
            data.avg_transaction_size = std::stod(transactionStr);
            
            // Calculate affordability index
            if (data.median_hh_income > 0) {
                data.affordability_index = data.avg_transaction_size / data.median_hh_income;
            }
            
            affordabilityData_.push_back(data);
            
            // Update state-district mapping
            if (stateDistrictMap_[state].empty() || 
                std::find(stateDistrictMap_[state].begin(), stateDistrictMap_[state].end(), district) == stateDistrictMap_[state].end()) {
                stateDistrictMap_[state].push_back(district);
            }
            
        } catch (const std::exception& e) {
            LOG_WARNING("Failed to parse line " + std::to_string(lineNum) + ": " + e.what());
        }
    }
    
    file.close();
    
    // Aggregate data by state
    for (const auto& [state, districts] : stateDistrictMap_) {
        AffordabilityData aggregated;
        aggregated.state = state;
        aggregated.district = "aggregated";
        
        double totalIncome = 0.0;
        double totalTransaction = 0.0;
        int count = 0;
        
        for (const auto& data : affordabilityData_) {
            if (data.state == state) {
                totalIncome += data.median_hh_income;
                totalTransaction += data.avg_transaction_size;
                count++;
            }
        }
        
        if (count > 0) {
            aggregated.median_hh_income = totalIncome / count;
            aggregated.avg_transaction_size = totalTransaction / count;
            if (aggregated.median_hh_income > 0) {
                aggregated.affordability_index = aggregated.avg_transaction_size / aggregated.median_hh_income;
            }
            stateAggregatedData_[state] = aggregated;
        }
    }
    
    affordabilityLoaded_ = !affordabilityData_.empty();
    LOG_INFO("Loaded " + std::to_string(affordabilityData_.size()) + " affordability records across " +
             std::to_string(stateDistrictMap_.size()) + " states");
    
    return affordabilityLoaded_;
}

bool SachetPricingModel::loadPriceElasticity(const std::string& csvPath) {
    LOG_INFO("Loading price elasticity data from: " + csvPath);
    
    std::ifstream file(csvPath);
    if (!file.is_open()) {
        LOG_ERROR("Failed to open elasticity data: " + csvPath);
        return false;
    }
    
    elasticityData_.clear();
    
    std::string line;
    bool header = true;
    int lineNum = 0;
    
    while (std::getline(file, line)) {
        lineNum++;
        
        if (header) {
            header = false;
            continue;
        }
        
        if (line.empty()) continue;
        
        std::stringstream ss(line);
        std::string category, tier, elasticityStr, basePriceStr;
        
        std::getline(ss, category, ',');
        std::getline(ss, tier, ',');
        std::getline(ss, elasticityStr, ',');
        std::getline(ss, basePriceStr, ',');
        
        // Trim whitespace
        auto trim = [](std::string& s) {
            size_t start = s.find_first_not_of(" \t\r\n");
            if (start == std::string::npos) {
                s = "";
                return;
            }
            size_t end = s.find_last_not_of(" \t\r\n");
            s = s.substr(start, end - start + 1);
        };
        
        trim(category);
        trim(tier);
        trim(elasticityStr);
        trim(basePriceStr);
        
        if (category.empty() || tier.empty()) continue;
        
        PriceElasticity data;
        data.category = category;
        data.tier = tier;
        
        try {
            data.elasticity_coefficient = std::stod(elasticityStr);
            data.base_price = std::stod(basePriceStr);
            
            std::string key = makeElasticityKey(category, tier);
            elasticityData_[key] = data;
            
        } catch (const std::exception& e) {
            LOG_WARNING("Failed to parse line " + std::to_string(lineNum) + ": " + e.what());
        }
    }
    
    file.close();
    
    elasticityLoaded_ = !elasticityData_.empty();
    LOG_INFO("Loaded " + std::to_string(elasticityData_.size()) + " elasticity records");
    
    return elasticityLoaded_;
}

PricePoint SachetPricingModel::computeOptimalPricePoint(const std::string& sku_category,
                                                       const std::string& target_tier,
                                                       const std::string& target_state) {
    LOG_INFO("Computing optimal price point for " + sku_category + " in " + target_state + " (" + target_tier + " tier)");
    
    PricePoint result;
    result.tier = target_tier;
    
    // Check if tier config exists
    auto tierIt = tierConfigs_.find(target_tier);
    if (tierIt == tierConfigs_.end()) {
        LOG_ERROR("Unknown tier: " + target_tier);
        return result;
    }
    
    const TierConfig& tierConfig = tierIt->second;
    
    // Get affordability ceiling for the state
    double affordabilityCeiling = getAffordabilityCeiling(target_state, target_tier);
    if (affordabilityCeiling <= 0) {
        LOG_WARNING("Could not determine affordability ceiling for " + target_state);
        affordabilityCeiling = 50.0; // Default fallback
    }
    
    // Get elasticity coefficient
    double elasticity = getElasticityCoefficient(sku_category, target_tier);
    
    // Get base price from elasticity data
    std::string key = makeElasticityKey(sku_category, target_tier);
    double basePrice = 50.0; // Default
    auto elIt = elasticityData_.find(key);
    if (elIt != elasticityData_.end()) {
        basePrice = elIt->second.base_price;
    }
    
    // Estimate base demand
    double baseDemand = estimateBaseDemand(sku_category, target_state);
    
    // Search for optimal price within affordability ceiling
    double bestScore = 0.0;
    double optimalPrice = 0.0;
    double optimalPackSize = tierConfig.min_pack_size;
    double optimalMargin = tierConfig.min_margin_pct;
    
    // Try different price points (increments of 5 from min to affordability ceiling)
    double minPrice = 5.0;
    double maxPrice = affordabilityCeiling;
    double priceIncrement = 5.0;
    
    for (double price = minPrice; price <= maxPrice; price += priceIncrement) {
        // Calculate pack size for this price point
        double packSize = determineOptimalPackSize(sku_category, target_tier, price);
        
        // Calculate margin
        double marginPct = tierConfig.target_margin_pct;
        
        // Calculate demand change using elasticity formula: delta_demand = elasticity × (delta_price / base_price)
        double priceRatio = (price - basePrice) / basePrice;
        double demandChange = elasticity * priceRatio;
        double expectedDemand = baseDemand * (1.0 + demandChange);
        
        // Ensure demand doesn't go negative
        expectedDemand = std::max(0.0, expectedDemand);
        
        // Calculate volume × margin score
        double volume = expectedDemand;
        double score = calculateVolumeMarginScore(volume, price, marginPct);
        
        LOG_DEBUG("Price: " + std::to_string(price) + ", Pack: " + std::to_string(packSize) +
                  ", Demand: " + std::to_string(expectedDemand) + ", Score: " + std::to_string(score));
        
        // Check if this is the best score
        if (score > bestScore) {
            bestScore = score;
            optimalPrice = price;
            optimalPackSize = packSize;
            optimalMargin = marginPct;
        }
    }
    
    // Fill result
    result.mrp = optimalPrice;
    result.pack_size_ml_or_g = optimalPackSize;
    result.margin_percentage = optimalMargin * 100.0;
    result.volume_optimization_score = bestScore;
    
    // Calculate expected units per household per month
    double monthlyDemand = estimateBaseDemand(sku_category, target_state) * 30.0 / 7.0; // Weekly to monthly
    double priceRatio = (optimalPrice - basePrice) / basePrice;
    double demandChange = elasticity * priceRatio;
    result.expected_units_per_hh_per_month = monthlyDemand * (1.0 + demandChange);
    
    LOG_INFO("Optimal price point computed: MRP=" + std::to_string(result.mrp) +
             ", Pack=" + std::to_string(result.pack_size_ml_or_g) +
             ", Monthly Units=" + std::to_string(result.expected_units_per_hh_per_month));
    
    return result;
}

SachetSpec SachetPricingModel::getSachetRecommendation(const Recommendation::ProductIdea& product_idea) {
    LOG_INFO("Generating sachet recommendation for: " + product_idea.idea_id);
    
    SachetSpec spec;
    
    // Get optimal price point
    PricePoint pricePoint = computeOptimalPricePoint(
        product_idea.suggested_category,
        product_idea.price_tier,
        product_idea.target_states.empty() ? "" : product_idea.target_states[0]
    );
    
    spec.price_inr = pricePoint.mrp;
    spec.pack_size = pricePoint.pack_size_ml_or_g;
    spec.pack_type = determinePackType(spec.pack_size, spec.price_inr);
    
    // Calculate affordability score
    double stateIncome = computeMedianIncomeForState(
        product_idea.target_states.empty() ? "" : product_idea.target_states[0]
    );
    if (stateIncome > 0) {
        spec.affordability_score = 1.0 - (spec.price_inr / (stateIncome * 0.1)); // % of monthly income
        spec.affordability_score = std::max(0.0, std::min(1.0, spec.affordability_score));
    }
    
    // Calculate expected uptake based on price tier and affordability
    if (product_idea.price_tier == "economy") {
        spec.expected_uptake = 0.7 + (spec.affordability_score * 0.25); // 70-95%
    } else if (product_idea.price_tier == "mid") {
        spec.expected_uptake = 0.5 + (spec.affordability_score * 0.3);  // 50-80%
    } else {
        spec.expected_uptake = 0.3 + (spec.affordability_score * 0.3);  // 30-60%
    }
    
    // Generate rationale
    std::stringstream rationale;
    rationale << "Sachet recommendation based on " << product_idea.price_tier << " tier pricing. ";
    rationale << "Optimal price of ₹" << std::fixed << std::setprecision(2) << spec.price_inr;
    rationale << " for " << spec.pack_size << "ml/g " << spec.pack_type << ". ";
    rationale << "Expected monthly uptake: " << std::setprecision(1) << (spec.expected_uptake * 100) << "%.";
    spec.rationale = rationale.str();
    
    LOG_INFO("Sachet recommendation generated: Price=₹" + std::to_string(spec.price_inr) +
             ", Size=" + std::to_string(spec.pack_size) + spec.pack_type);
    
    return spec;
}

double SachetPricingModel::getAffordabilityCeiling(const std::string& state, const std::string& tier) {
    auto tierIt = tierConfigs_.find(tier);
    if (tierIt == tierConfigs_.end()) {
        return 0.0;
    }
    
    double medianIncome = computeMedianIncomeForState(state);
    if (medianIncome <= 0) {
        return 0.0;
    }
    
    // Affordability ceiling = median income × tier's max affordability percentage
    return medianIncome * tierIt->second.max_affordability_pct;
}

double SachetPricingModel::calculateDeltaDemand(double elasticity, double delta_price, double base_price) {
    // Formula: delta_demand = elasticity × (delta_price / base_price)
    if (base_price <= 0) {
        return 0.0;
    }
    return elasticity * (delta_price / base_price);
}

double SachetPricingModel::calculateVolumeMarginScore(double volume, double price, double margin_pct) {
    // Volume × margin score
    double revenue = volume * price;
    double marginAmount = revenue * margin_pct;
    return volume * marginAmount; // Higher volume and higher margin = better score
}

double SachetPricingModel::getElasticityCoefficient(const std::string& category, const std::string& tier) {
    std::string key = makeElasticityKey(category, tier);
    auto it = elasticityData_.find(key);
    if (it != elasticityData_.end()) {
        return it->second.elasticity_coefficient;
    }
    
    // Default elasticity values by tier
    if (tier == "economy") return -2.0;  // Highly elastic
    if (tier == "mid") return -1.5;      // Moderately elastic
    if (tier == "premium") return -0.8;  // Less elastic
    
    return -1.5; // Default
}

std::vector<std::string> SachetPricingModel::getAvailableStates() const {
    std::vector<std::string> states;
    for (const auto& [state, _] : stateDistrictMap_) {
        states.push_back(state);
    }
    return states;
}

std::vector<std::string> SachetPricingModel::getDistrictsForState(const std::string& state) const {
    auto it = stateDistrictMap_.find(state);
    if (it != stateDistrictMap_.end()) {
        return it->second;
    }
    return {};
}

AffordabilityData SachetPricingModel::getAffordabilityData(const std::string& state, const std::string& district) {
    if (district.empty() || district == "aggregated") {
        auto it = stateAggregatedData_.find(state);
        if (it != stateAggregatedData_.end()) {
            return it->second;
        }
    } else {
        for (const auto& data : affordabilityData_) {
            if (data.state == state && data.district == district) {
                return data;
            }
        }
    }
    
    return AffordabilityData();
}

double SachetPricingModel::computeMedianIncomeForState(const std::string& state) {
    auto it = stateAggregatedData_.find(state);
    if (it != stateAggregatedData_.end()) {
        return it->second.median_hh_income;
    }
    
    // Try to compute from raw data
    double totalIncome = 0.0;
    int count = 0;
    
    for (const auto& data : affordabilityData_) {
        if (data.state == state) {
            totalIncome += data.median_hh_income;
            count++;
        }
    }
    
    if (count > 0) {
        return totalIncome / count;
    }
    
    return 15000.0; // Default median income (INR per month)
}

double SachetPricingModel::computeAvgTransactionSizeForState(const std::string& state) {
    auto it = stateAggregatedData_.find(state);
    if (it != stateAggregatedData_.end()) {
        return it->second.avg_transaction_size;
    }
    
    // Try to compute from raw data
    double totalTransaction = 0.0;
    int count = 0;
    
    for (const auto& data : affordabilityData_) {
        if (data.state == state) {
            totalTransaction += data.avg_transaction_size;
            count++;
        }
    }
    
    if (count > 0) {
        return totalTransaction / count;
    }
    
    return 50.0; // Default transaction size (INR)
}

std::string SachetPricingModel::makeElasticityKey(const std::string& category, const std::string& tier) {
    return category + "|" + tier;
}

double SachetPricingModel::determineOptimalPackSize(const std::string& category, const std::string& tier, double target_price) {
    auto tierIt = tierConfigs_.find(tier);
    if (tierIt == tierConfigs_.end()) {
        return 100.0; // Default
    }
    
    const TierConfig& config = tierIt->second;
    
    // Pack size is proportional to price within tier bounds
    double priceRatio = target_price / 100.0; // Normalize to 100 INR
    double packSize = config.min_pack_size + (config.max_pack_size - config.min_pack_size) * priceRatio;
    
    // Clamp to tier bounds
    packSize = std::max(config.min_pack_size, std::min(config.max_pack_size, packSize));
    
    return packSize;
}

double SachetPricingModel::calculateExpectedDemand(double base_demand, double elasticity, double price_ratio) {
    // delta_demand = elasticity × price_ratio
    double demandChange = elasticity * price_ratio;
    return base_demand * (1.0 + demandChange);
}

double SachetPricingModel::estimateBaseDemand(const std::string& category, const std::string& state) {
    // Estimate base weekly demand per household based on category
    // These are approximate base values (units per week)
    std::map<std::string, double> categoryDemand = {
        {"sweets", 0.5},         // 0.5 times per week
        {"food", 7.0},           // Daily
        {"beverages", 3.5},      // Every other day
        {"personal_care", 2.0},  // Twice a week
        {"home_care", 1.0},      // Weekly
        {"apparel", 0.1},       // Rarely
        {"groceries", 5.0},     // Frequent
        {"detergent", 0.5},      // Bi-weekly
        {"snacks", 3.0},         // Few times a week
        {"dairy", 4.0}           // Multiple times a week
    };
    
    auto it = categoryDemand.find(category);
    if (it != categoryDemand.end()) {
        return it->second;
    }
    
    return 1.0; // Default 1 unit per week
}

std::string SachetPricingModel::determinePackType(double pack_size, double price) {
    if (pack_size <= 20.0) {
        return "sachet";
    } else if (pack_size <= 100.0) {
        return "mini_pack";
    } else {
        return "standard_pack";
    }
}

} // namespace Pricing
} // namespace ConsumerAI
