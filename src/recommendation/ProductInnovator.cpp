#include "recommendation/ProductInnovator.h"
#include "utils/Logger.h"
#include <algorithm>

namespace ConsumerAI {
namespace Recommendation {

ProductInnovator::ProductInnovator() {
    initializeMarketConstraints();
    LOG_INFO("ProductInnovator initialized");
}

ProductInnovator::~ProductInnovator() {
    LOG_INFO("ProductInnovator destroyed");
}

std::vector<ProductConcept> ProductInnovator::generateProductConcepts(
    const std::vector<Trend>& trends,
    const std::vector<ConsumerPreference>& preferences) {
    
    LOG_INFO("Generating product concepts");
    
    std::vector<ProductConcept> concepts;
    
    for (const auto& trend : trends) {
        if (trend.strength > 0.5) {
            ProductConcept concept;
            concept.conceptId = "concept_" + trend.category + "_" + std::to_string(rand());
            concept.name = "Innovative " + trend.category;
            concept.category = trend.category;
            concept.description = "Product concept aligned with " + trend.direction + " trend";
            concept.targetDemographic = "Mass market";
            concept.pricePoint = calculatePriceSensitivity("all_india");
            
            // Add local ingredients
            auto ingredients = suggestLocalIngredients(trend.category);
            concept.keyIngredients = ingredients;
            
            // Add packaging options
            concept.packagingOptions = suggestPackagingForIndianMarket();
            
            // Add unique selling points
            concept.uniqueSellingPoints.push_back("Trend-aligned features");
            concept.uniqueSellingPoints.push_back("Local market adaptation");
            concept.uniqueSellingPoints.push_back("Competitive pricing");
            
            concepts.push_back(concept);
        }
    }
    
    LOG_INFO("Generated " + std::to_string(concepts.size()) + " product concepts");
    return concepts;
}

std::vector<InnovationGap> ProductInnovator::identifyInnovationGaps(
    const std::vector<ConsumerPreference>& preferences,
    const std::vector<Trend>& trends) {
    
    LOG_INFO("Identifying innovation gaps");
    
    std::vector<InnovationGap> gaps;
    
    // Analyze unmet needs from preferences
    std::map<std::string, int> categoryDemand;
    for (const auto& pref : preferences) {
        if (pref.importance > 0.7) {
            categoryDemand[pref.category]++;
        }
    }
    
    // Identify gaps where demand is high but trend strength is low
    for (const auto& [category, demand] : categoryDemand) {
        bool hasTrend = false;
        for (const auto& trend : trends) {
            if (trend.category == category && trend.strength > 0.5) {
                hasTrend = true;
                break;
            }
        }
        
        if (!hasTrend && demand > 5) {
            InnovationGap gap;
            gap.gapType = "unmet_demand";
            gap.description = "High demand in " + category + " with low market presence";
            gap.marketSize = static_cast<double>(demand) * 1000000;
            gap.competitionLevel = 0.3;
            gap.unmetNeeds.push_back("Better product options");
            gap.potentialSolutions.push_back("Innovative product development");
            
            gaps.push_back(gap);
        }
    }
    
    LOG_INFO("Identified " + std::to_string(gaps.size()) + " innovation gaps");
    return gaps;
}

double ProductInnovator::validateConcept(const ProductConcept& concept,
                                        const std::vector<ConsumerPreference>& preferences) {
    
    LOG_INFO("Validating concept: " + concept.name);
    
    double validationScore = 0.0;
    
    // Check alignment with preferences
    for (const auto& pref : preferences) {
        if (pref.category == concept.category) {
            validationScore += pref.importance;
        }
    }
    
    // Normalize score
    validationScore = preferences.empty() ? 0.5 : validationScore / preferences.size();
    
    return validationScore;
}

std::map<std::string, double> ProductInnovator::assessMarketReadiness(
    const ProductConcept& concept) {
    
    std::map<std::string, double> readiness;
    
    readiness["product_maturity"] = 0.7;
    readiness["market_acceptance"] = 0.8;
    readiness["regulatory_compliance"] = 0.9;
    readiness["supply_chain"] = 0.6;
    readiness["overall"] = 0.75;
    
    return readiness;
}

ProductConcept ProductInnovator::optimizeForIndianMarket(const ProductConcept& concept) {
    LOG_INFO("Optimizing concept for Indian market: " + concept.name);
    
    ProductConcept optimized = concept;
    
    // Adjust price point for Indian market
    optimized.pricePoint = concept.pricePoint * 0.8; // 20% cheaper
    
    // Add Indian-specific features
    optimized.uniqueSellingPoints.push_back("Localized for Indian consumers");
    optimized.uniqueSellingPoints.push_back("Value for money");
    
    // Adjust packaging
    if (optimized.packagingOptions.empty()) {
        optimized.packagingOptions = suggestPackagingForIndianMarket();
    }
    
    return optimized;
}

ProductConcept ProductInnovator::adaptForRegion(const ProductConcept& concept,
                                               const std::string& region) {
    LOG_INFO("Adapting concept for region: " + region);
    
    ProductConcept adapted = concept;
    
    // Adjust price based on regional sensitivity
    double regionalPriceFactor = calculatePriceSensitivity(region);
    adapted.pricePoint = concept.pricePoint * regionalPriceFactor;
    
    // Add regional cultural factors
    auto culturalFactors = identifyCulturalFactors(region);
    for (const auto& factor : culturalFactors) {
        adapted.uniqueSellingPoints.push_back(factor);
    }
    
    return adapted;
}

std::vector<std::string> ProductInnovator::analyzeCompetitors(const ProductConcept& concept) {
    LOG_INFO("Analyzing competitors for: " + concept.name);
    
    std::vector<std::string> competitors;
    
    // In a real implementation, this would query market databases
    competitors.push_back("Competitor A - " + concept.category);
    competitors.push_back("Competitor B - " + concept.category);
    competitors.push_back("Competitor C - " + concept.category);
    
    return competitors;
}

std::map<std::string, double> ProductInnovator::differentiateFromCompetitors(
    const ProductConcept& concept) {
    
    std::map<std::string, double> differentiation;
    
    differentiation["price_advantage"] = 0.7;
    differentiation["feature_innovation"] = 0.8;
    differentiation["quality_superiority"] = 0.6;
    differentiation["brand_positioning"] = 0.5;
    
    return differentiation;
}

void ProductInnovator::initializeMarketConstraints() {
    indianMarketConstraints_ = {
        "price_sensitivity",
        "regulatory_compliance",
        "local_sourcing",
        "cultural_relevance",
        "distribution_reach"
    };
    
    // Initialize regional preferences
    regionalPreferences_["north"] = {"spicy", "value_pack", "family_size"};
    regionalPreferences_["south"] = {"mild", "premium", "individual"};
    regionalPreferences_["east"] = {"traditional", "economy", "bulk"};
    regionalPreferences_["west"] = {"modern", "convenience", "quality"};
}

std::vector<std::string> ProductInnovator::suggestLocalIngredients(
    const std::string& category) {
    
    std::vector<std::string> ingredients;
    
    if (category == "food" || category == "beverages") {
        ingredients = {"turmeric", "cardamom", "cumin", "coriander", "ginger"};
    } else if (category == "personal_care") {
        ingredients = {"neem", "aloe_vera", "coconut_oil", "sandalwood"};
    } else if (category == "home_care") {
        ingredients = {"lemon", "vinegar", "baking_soda", "essential_oils"};
    }
    
    return ingredients;
}

std::vector<std::string> ProductInnovator::suggestPackagingForIndianMarket() {
    return {
        "small_sachets",
        "family_packs",
        "eco_friendly",
        "multi_language_labels",
        "tamper_evident"
    };
}

double ProductInnovator::calculatePriceSensitivity(const std::string& region) {
    // Price sensitivity factors by region (lower = more sensitive)
    std::map<std::string, double> sensitivity = {
        {"north", 0.85},
        {"south", 0.95},
        {"east", 0.75},
        {"west", 1.0},
        {"central", 0.8},
        {"all_india", 0.85}
    };
    
    auto it = sensitivity.find(region);
    return it != sensitivity.end() ? it->second : 0.85;
}

std::vector<std::string> ProductInnovator::identifyCulturalFactors(
    const std::string& region) {
    
    std::vector<std::string> factors;
    
    if (region == "north") {
        factors = {"festive_season_alignment", "family_orientation", "traditional_values"};
    } else if (region == "south") {
        factors = {"quality_focus", "health_conscious", "premium_preference"};
    } else if (region == "east") {
        factors = {"value_orientation", "cultural_tradition", "community_focus"};
    } else if (region == "west") {
        factors = {"modern_lifestyle", "convenience", "brand_awareness"};
    } else {
        factors = {"cultural_relevance", "local_adaptation", "community_trust"};
    }
    
    return factors;
}

} // namespace Recommendation
} // namespace ConsumerAI
