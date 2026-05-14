#include "consumer_preferences/RegionalAnalyzer.h"
#include "utils/Logger.h"
#include <algorithm>

namespace ConsumerAI {
namespace ConsumerPreferences {

RegionalAnalyzer::RegionalAnalyzer() {
    initializeCulturalDatabase();
    LOG_INFO("RegionalAnalyzer initialized");
}

RegionalAnalyzer::~RegionalAnalyzer() {
    LOG_INFO("RegionalAnalyzer destroyed");
}

std::vector<RegionalInsight> RegionalAnalyzer::analyzeRegion(const std::string& region) {
    LOG_INFO("Analyzing region: " + region);
    
    std::vector<RegionalInsight> insights;
    
    // Get cultural factors for the region
    auto culturalFactors = identifyCulturalFactors(region);
    
    for (const auto& factor : culturalFactors) {
        RegionalInsight insight;
        insight.region = region;
        insight.insightType = "cultural";
        insight.description = factor.factorName + " influences purchasing in " + region;
        insight.confidence = factor.influenceLevel;
        insight.actionableRecommendation = "Consider " + factor.factorName + 
                                          " in product design for " + region;
        
        insights.push_back(insight);
    }
    
    LOG_INFO("Generated " + std::to_string(insights.size()) + " insights for " + region);
    return insights;
}

std::map<std::string, std::vector<RegionalInsight>> RegionalAnalyzer::analyzeAllRegions() {
    LOG_INFO("Analyzing all regions");
    
    std::map<std::string, std::vector<RegionalInsight>> allInsights;
    
    std::vector<std::string> regions = {"north", "south", "east", "west", "central"};
    
    for (const auto& region : regions) {
        allInsights[region] = analyzeRegion(region);
    }
    
    return allInsights;
}

std::vector<CulturalFactor> RegionalAnalyzer::identifyCulturalFactors(
    const std::string& region) {
    
    auto it = culturalDatabase_.find(region);
    if (it != culturalDatabase_.end()) {
        return it->second;
    }
    
    // Return generic factors if region not found
    return {
        {"family_orientation", "Strong family values influence purchases", 0.8, {"food", "apparel"}, {region}},
        {"price_sensitivity", "Price is a key decision factor", 0.9, {"all"}, {region}}
    };
}

std::map<std::string, std::vector<CulturalFactor>> 
RegionalAnalyzer::analyzeCulturalFactorsAcrossIndia() {
    
    LOG_INFO("Analyzing cultural factors across India");
    return culturalDatabase_;
}

std::map<std::string, double> RegionalAnalyzer::compareRegions(
    const std::string& region1,
    const std::string& region2) {
    
    LOG_INFO("Comparing regions: " + region1 + " vs " + region2);
    
    std::map<std::string, double> comparison;
    
    auto factors1 = identifyCulturalFactors(region1);
    auto factors2 = identifyCulturalFactors(region2);
    
    // Compare cultural alignment
    double alignment = 0.0;
    for (const auto& f1 : factors1) {
        for (const auto& f2 : factors2) {
            if (f1.factorName == f2.factorName) {
                alignment += (f1.influenceLevel + f2.influenceLevel) / 2.0;
            }
        }
    }
    
    comparison["cultural_alignment"] = alignment / std::max(factors1.size(), factors2.size());
    comparison["market_similarity"] = 0.7; // Placeholder
    comparison["opportunity_overlap"] = 0.6; // Placeholder
    
    return comparison;
}

std::vector<std::string> RegionalAnalyzer::findRegionalClusters(
    const std::map<std::string, RegionalProfile>& profiles) {
    
    LOG_INFO("Finding regional clusters");
    
    std::vector<std::string> clusters;
    
    // Simple clustering based on spending power
    std::vector<std::string> highSpending;
    std::vector<std::string> mediumSpending;
    std::vector<std::string> lowSpending;
    
    for (const auto& [region, profile] : profiles) {
        if (profile.averageSpendingPower > 80000) {
            highSpending.push_back(region);
        } else if (profile.averageSpendingPower > 60000) {
            mediumSpending.push_back(region);
        } else {
            lowSpending.push_back(region);
        }
    }
    
    if (!highSpending.empty()) clusters.push_back("High Spending: " + 
        std::accumulate(highSpending.begin(), highSpending.end(), std::string("")));
    if (!mediumSpending.empty()) clusters.push_back("Medium Spending: " + 
        std::accumulate(mediumSpending.begin(), mediumSpending.end(), std::string("")));
    if (!lowSpending.empty()) clusters.push_back("Low Spending: " + 
        std::accumulate(lowSpending.begin(), lowSpending.end(), std::string("")));
    
    return clusters;
}

std::vector<std::string> RegionalAnalyzer::identifyRegionalOpportunities(
    const std::string& region) {
    
    LOG_INFO("Identifying opportunities in region: " + region);
    
    std::vector<std::string> opportunities;
    
    if (region == "north") {
        opportunities = {"festive_season_products", "family_packs", "traditional_items"};
    } else if (region == "south") {
        opportunities = {"premium_products", "health_focused", "quality_items"};
    } else if (region == "east") {
        opportunities = {"value_products", "traditional_crafts", "bulk_packs"};
    } else if (region == "west") {
        opportunities = {"modern_products", "convenience_items", "premium_brands"};
    } else {
        opportunities = {"generic_opportunities", "value_products", "quality_items"};
    }
    
    return opportunities;
}

std::map<std::string, double> RegionalAnalyzer::calculateMarketPotential(
    const std::string& region,
    const std::string& category) {
    
    std::map<std::string, double> potential;
    
    // Simplified market potential calculation
    if (region == "north" && category == "food") {
        potential["market_size"] = 0.9;
        potential["growth_rate"] = 0.8;
        potential["competition"] = 0.7;
    } else if (region == "south" && category == "personal_care") {
        potential["market_size"] = 0.85;
        potential["growth_rate"] = 0.75;
        potential["competition"] = 0.6;
    } else {
        potential["market_size"] = 0.7;
        potential["growth_rate"] = 0.65;
        potential["competition"] = 0.5;
    }
    
    return potential;
}

void RegionalAnalyzer::initializeCulturalDatabase() {
    // North India cultural factors
    std::vector<CulturalFactor> northFactors = {
        {"festive_orientation", "Strong influence of festivals on purchasing", 0.9, 
         {"food", "apparel", "gifts"}, {"north"}},
        {"family_centric", "Family needs drive purchase decisions", 0.85,
         {"food", "home_care"}, {"north"}},
        {"traditional_values", "Preference for traditional products", 0.8,
         {"food", "apparel"}, {"north"}},
        {"price_conscious", "High price sensitivity for daily items", 0.75,
         {"food", "groceries"}, {"north"}}
    };
    culturalDatabase_["north"] = northFactors;
    
    // South India cultural factors
    std::vector<CulturalFactor> southFactors = {
        {"quality_focus", "Willingness to pay for quality", 0.85,
         {"personal_care", "food"}, {"south"}},
        {"health_conscious", "Health influences purchase decisions", 0.8,
         {"food", "personal_care"}, {"south"}},
        {"brand_loyalty", "Strong brand preferences", 0.75,
         {"all"}, {"south"}},
        {"modern_outlook", "Open to new products", 0.7,
         {"electronics", "fashion"}, {"south"}}
    };
    culturalDatabase_["south"] = southFactors;
    
    // East India cultural factors
    std::vector<CulturalFactor> eastFactors = {
        {"cultural_tradition", "Strong cultural attachment", 0.9,
         {"food", "textiles"}, {"east"}},
        {"value_seeking", "Focus on value for money", 0.85,
         {"all"}, {"east"}},
        {"community_influence", "Community opinions matter", 0.8,
         {"food", "apparel"}, {"east"}},
        {"artisan_preference", "Preference for local crafts", 0.75,
         {"handicrafts", "textiles"}, {"east"}}
    };
    culturalDatabase_["east"] = eastFactors;
    
    // West India cultural factors
    std::vector<CulturalFactor> westFactors = {
        {"business_orientation", "Professional image matters", 0.85,
         {"apparel", "electronics"}, {"west"}},
        {"modern_lifestyle", "Adoption of modern products", 0.8,
         {"all"}, {"west"}},
        {"brand_awareness", "High brand consciousness", 0.75,
         {"all"}, {"west"}},
        {"convenience_seeking", "Preference for convenience", 0.7,
         {"food", "home_care"}, {"west"}}
    };
    culturalDatabase_["west"] = westFactors;
    
    LOG_INFO("Cultural database initialized with " + 
             std::to_string(culturalDatabase_.size()) + " regions");
}

std::vector<std::string> RegionalAnalyzer::getNorthIndianStates() {
    return {"Delhi", "Punjab", "Haryana", "Uttar Pradesh", "Himachal Pradesh", "Jammu & Kashmir"};
}

std::vector<std::string> RegionalAnalyzer::getSouthIndianStates() {
    return {"Tamil Nadu", "Karnataka", "Kerala", "Andhra Pradesh", "Telangana"};
}

std::vector<std::string> RegionalAnalyzer::getEastIndianStates() {
    return {"West Bengal", "Odisha", "Bihar", "Jharkhand", "Assam"};
}

std::vector<std::string> RegionalAnalyzer::getWestIndianStates() {
    return {"Maharashtra", "Gujarat", "Rajasthan", "Goa", "Madhya Pradesh"};
}

std::vector<std::string> RegionalAnalyzer::getCentralIndianStates() {
    return {"Madhya Pradesh", "Chhattisgarh"};
}

double RegionalAnalyzer::calculateCulturalAlignment(const std::string& region,
                                                   const CulturalFactor& factor) {
    // Simplified alignment calculation
    return factor.influenceLevel;
}

std::vector<RegionalInsight> RegionalAnalyzer::generateInsightsFromPreferences(
    const RegionalProfile& profile) {
    
    std::vector<RegionalInsight> insights;
    
    for (const auto& pref : profile.preferredCategories) {
        RegionalInsight insight;
        insight.region = profile.region;
        insight.insightType = "preference";
        insight.description = pref + " is highly preferred in " + profile.region;
        insight.confidence = profile.categoryAffinity[pref];
        insight.actionableRecommendation = "Focus on " + pref + " products for " + profile.region;
        
        insights.push_back(insight);
    }
    
    return insights;
}

} // namespace ConsumerPreferences
} // namespace ConsumerAI
