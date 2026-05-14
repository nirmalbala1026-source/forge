#pragma once

#include <string>
#include <vector>
#include <map>
#include "../trend_analysis/TrendAnalyzer.h"
#include "../consumer_preferences/IndianPreferences.h"

namespace ConsumerAI {
namespace Recommendation {

struct ProductRecommendation {
    std::string productId;
    std::string productName;
    std::string category;
    std::string description;
    double relevanceScore;
    std::vector<std::string> targetSegments;
    std::map<std::string, double> featureScores;
    std::string rationale;
    double marketPotential;
    std::string launchTiming;
};

struct InnovationSuggestion {
    std::string innovationId;
    std::string title;
    std::string description;
    std::vector<std::string> keyFeatures;
    std::string targetMarket;
    double feasibilityScore;
    double marketFitScore;
    std::vector<std::string> requiredResources;
    std::string estimatedTimeline;
    std::vector<std::string> competitorAnalysis;
};

class RecommendationEngine {
public:
    RecommendationEngine();
    ~RecommendationEngine();

    // Main recommendation functions
    std::vector<ProductRecommendation> generateRecommendations(
        const std::vector<Trend>& trends,
        const std::vector<ConsumerPreference>& preferences);
    std::vector<InnovationSuggestion> suggestInnovations(
        const std::vector<Trend>& trends,
        const std::vector<ConsumerPreference>& preferences);
    
    // Personalized recommendations
    std::vector<ProductRecommendation> getPersonalizedRecommendations(
        const std::string& consumerId,
        const std::vector<Trend>& trends);
    
    // Market-based recommendations
    std::vector<ProductRecommendation> getMarketOpportunities(
        const std::map<std::string, std::vector<Trend>>& regionalTrends);
    
    // Scoring and ranking
    void rankRecommendations(std::vector<ProductRecommendation>& recommendations);
    double calculateMarketFit(const ProductRecommendation& recommendation,
                             const std::vector<ConsumerPreference>& preferences);
    
    // Configuration
    void setRecommendationStrategy(const std::string& strategy);
    void setDiversityFactor(double factor) { diversityFactor_ = factor; }

private:
    std::string recommendationStrategy_;
    double diversityFactor_;
    
    std::vector<ProductRecommendation> filterByPreferences(
        const std::vector<ProductRecommendation>& recommendations,
        const std::vector<ConsumerPreference>& preferences);
    std::vector<ProductRecommendation> applyDiversity(
        const std::vector<ProductRecommendation>& recommendations);
    double calculateTrendAlignment(const ProductRecommendation& recommendation,
                                   const std::vector<Trend>& trends);
    std::string generateRationale(const ProductRecommendation& recommendation,
                                 const std::vector<Trend>& trends);
};

} // namespace Recommendation
} // namespace ConsumerAI
