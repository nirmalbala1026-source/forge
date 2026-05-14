#include "recommendation/RecommendationEngine.h"
#include "utils/Logger.h"
#include <algorithm>

namespace ConsumerAI {
namespace Recommendation {

RecommendationEngine::RecommendationEngine() 
    : recommendationStrategy_("hybrid"), diversityFactor_(0.3) {
    LOG_INFO("RecommendationEngine initialized");
}

RecommendationEngine::~RecommendationEngine() {
    LOG_INFO("RecommendationEngine destroyed");
}

std::vector<ProductRecommendation> RecommendationEngine::generateRecommendations(
    const std::vector<Trend>& trends,
    const std::vector<ConsumerPreference>& preferences) {
    
    LOG_INFO("Generating product recommendations");
    
    std::vector<ProductRecommendation> recommendations;
    
    // Generate recommendations based on trends
    for (const auto& trend : trends) {
        if (trend.strength > 0.5) {
            ProductRecommendation rec;
            rec.productId = "prod_" + trend.category + "_" + std::to_string(rand());
            rec.productName = "Innovative " + trend.category + " Product";
            rec.category = trend.category;
            rec.description = "Product aligned with " + trend.direction + " trend in " + trend.category;
            rec.relevanceScore = trend.strength;
            rec.marketPotential = trend.confidence;
            rec.launchTiming = trend.timeHorizon;
            
            rec.targetSegments.push_back(trend.affectedRegions[0]);
            
            recommendations.push_back(rec);
        }
    }
    
    // Filter by preferences
    recommendations = filterByPreferences(recommendations, preferences);
    
    // Apply diversity
    recommendations = applyDiversity(recommendations);
    
    // Rank recommendations
    rankRecommendations(recommendations);
    
    LOG_INFO("Generated " + std::to_string(recommendations.size()) + " recommendations");
    return recommendations;
}

std::vector<InnovationSuggestion> RecommendationEngine::suggestInnovations(
    const std::vector<Trend>& trends,
    const std::vector<ConsumerPreference>& preferences) {
    
    LOG_INFO("Suggesting product innovations");
    
    std::vector<InnovationSuggestion> suggestions;
    
    for (const auto& trend : trends) {
        if (trend.strength > 0.6) {
            InnovationSuggestion suggestion;
            suggestion.innovationId = "innov_" + trend.category + "_" + std::to_string(rand());
            suggestion.title = "Next-Gen " + trend.category;
            suggestion.description = "Innovation addressing " + trend.direction + " market trend";
            suggestion.targetMarket = trend.affectedRegions[0];
            suggestion.feasibilityScore = 0.8;
            suggestion.marketFitScore = trend.confidence;
            suggestion.estimatedTimeline = trend.timeHorizon == "long-term" ? "12-18 months" : "6-12 months";
            
            // Add key features based on trend
            suggestion.keyFeatures.push_back("Trend-aligned design");
            suggestion.keyFeatures.push_back("Local market adaptation");
            suggestion.keyFeatures.push_back("Competitive pricing");
            
            suggestions.push_back(suggestion);
        }
    }
    
    LOG_INFO("Generated " + std::to_string(suggestions.size()) + " innovation suggestions");
    return suggestions;
}

std::vector<ProductRecommendation> RecommendationEngine::getPersonalizedRecommendations(
    const std::string& consumerId,
    const std::vector<Trend>& trends) {
    
    LOG_INFO("Getting personalized recommendations for consumer: " + consumerId);
    
    std::vector<ProductRecommendation> recommendations;
    
    // In a real implementation, this would use consumer-specific data
    // For now, return trend-based recommendations
    
    for (const auto& trend : trends) {
        ProductRecommendation rec;
        rec.productId = "personal_" + consumerId + "_" + trend.category;
        rec.productName = "Personalized " + trend.category;
        rec.category = trend.category;
        rec.relevanceScore = trend.strength * 0.9;
        rec.marketPotential = trend.confidence;
        
        recommendations.push_back(rec);
    }
    
    return recommendations;
}

std::vector<ProductRecommendation> RecommendationEngine::getMarketOpportunities(
    const std::map<std::string, std::vector<Trend>>& regionalTrends) {
    
    LOG_INFO("Identifying market opportunities");
    
    std::vector<ProductRecommendation> opportunities;
    
    for (const auto& [region, trends] : regionalTrends) {
        for (const auto& trend : trends) {
            if (trend.strength > 0.7) {
                ProductRecommendation rec;
                rec.productId = "opp_" + region + "_" + trend.category;
                rec.productName = "Market Opportunity: " + trend.category + " in " + region;
                rec.category = trend.category;
                rec.relevanceScore = trend.strength;
                rec.marketPotential = trend.confidence;
                rec.launchTiming = trend.timeHorizon;
                
                opportunities.push_back(rec);
            }
        }
    }
    
    return opportunities;
}

void RecommendationEngine::rankRecommendations(
    std::vector<ProductRecommendation>& recommendations) {
    
    std::sort(recommendations.begin(), recommendations.end(),
              [](const ProductRecommendation& a, const ProductRecommendation& b) {
                  return a.relevanceScore > b.relevanceScore;
              });
}

double RecommendationEngine::calculateMarketFit(
    const ProductRecommendation& recommendation,
    const std::vector<ConsumerPreference>& preferences) {
    
    double fitScore = 0.0;
    
    for (const auto& pref : preferences) {
        if (pref.category == recommendation.category) {
            fitScore += pref.importance;
        }
    }
    
    return preferences.empty() ? recommendation.relevanceScore : 
           fitScore / preferences.size();
}

void RecommendationEngine::setRecommendationStrategy(const std::string& strategy) {
    recommendationStrategy_ = strategy;
    LOG_INFO("Recommendation strategy set to: " + strategy);
}

std::vector<ProductRecommendation> RecommendationEngine::filterByPreferences(
    const std::vector<ProductRecommendation>& recommendations,
    const std::vector<ConsumerPreference>& preferences) {
    
    if (preferences.empty()) {
        return recommendations;
    }
    
    std::vector<ProductRecommendation> filtered;
    
    for (const auto& rec : recommendations) {
        bool matches = false;
        for (const auto& pref : preferences) {
            if (rec.category == pref.category && pref.importance > 0.5) {
                matches = true;
                break;
            }
        }
        
        if (matches) {
            filtered.push_back(rec);
        }
    }
    
    return filtered.empty() ? recommendations : filtered;
}

std::vector<ProductRecommendation> RecommendationEngine::applyDiversity(
    const std::vector<ProductRecommendation>& recommendations) {
    
    if (recommendations.size() <= 1) {
        return recommendations;
    }
    
    std::vector<ProductRecommendation> diverse;
    std::map<std::string, bool> seenCategories;
    
    for (const auto& rec : recommendations) {
        if (!seenCategories[rec.category]) {
            diverse.push_back(rec);
            seenCategories[rec.category] = true;
        }
    }
    
    // Add remaining recommendations up to diversity factor
    size_t maxAdditional = static_cast<size_t>(recommendations.size() * diversityFactor_);
    for (const auto& rec : recommendations) {
        if (diverse.size() >= recommendations.size() || 
            diverse.size() >= maxAdditional + seenCategories.size()) {
            break;
        }
        
        if (!seenCategories[rec.category]) {
            diverse.push_back(rec);
        }
    }
    
    return diverse;
}

double RecommendationEngine::calculateTrendAlignment(
    const ProductRecommendation& recommendation,
    const std::vector<Trend>& trends) {
    
    double alignment = 0.0;
    
    for (const auto& trend : trends) {
        if (trend.category == recommendation.category) {
            alignment = trend.strength;
            break;
        }
    }
    
    return alignment;
}

std::string RecommendationEngine::generateRationale(
    const ProductRecommendation& recommendation,
    const std::vector<Trend>& trends) {
    
    std::string rationale = "Recommended based on ";
    
    for (const auto& trend : trends) {
        if (trend.category == recommendation.category) {
            rationale += trend.direction + " trend in " + trend.category + 
                        " with " + std::to_string(static_cast<int>(trend.strength * 100)) + 
                        "% confidence";
            break;
        }
    }
    
    return rationale;
}

} // namespace Recommendation
} // namespace ConsumerAI
