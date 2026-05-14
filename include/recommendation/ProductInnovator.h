#pragma once

#include <string>
#include <vector>
#include <map>
#include "../trend_analysis/TrendAnalyzer.h"
#include "../consumer_preferences/IndianPreferences.h"

namespace ConsumerAI {
namespace Recommendation {

struct ProductConcept {
    std::string conceptId;
    std::string name;
    std::string category;
    std::string description;
    std::vector<std::string> keyIngredients;
    std::vector<std::string> packagingOptions;
    std::map<std::string, double> attributeScores;
    std::string targetDemographic;
    double pricePoint;
    std::vector<std::string> uniqueSellingPoints;
};

struct InnovationGap {
    std::string gapType;
    std::string description;
    double marketSize;
    double competitionLevel;
    std::vector<std::string> unmetNeeds;
    std::vector<std::string> potentialSolutions;
};

class ProductInnovator {
public:
    ProductInnovator();
    ~ProductInnovator();

    // Innovation generation
    std::vector<ProductConcept> generateProductConcepts(
        const std::vector<Trend>& trends,
        const std::vector<ConsumerPreference>& preferences);
    std::vector<InnovationGap> identifyInnovationGaps(
        const std::vector<ConsumerPreference>& preferences,
        const std::vector<Trend>& trends);
    
    // Concept validation
    double validateConcept(const ProductConcept& concept,
                          const std::vector<ConsumerPreference>& preferences);
    std::map<std::string, double> assessMarketReadiness(
        const ProductConcept& concept);
    
    // Product optimization
    ProductConcept optimizeForIndianMarket(const ProductConcept& concept);
    ProductConcept adaptForRegion(const ProductConcept& concept,
                                 const std::string& region);
    
    // Competitive analysis
    std::vector<std::string> analyzeCompetitors(const ProductConcept& concept);
    std::map<std::string, double> differentiateFromCompetitors(
        const ProductConcept& concept);

private:
    std::vector<std::string> indianMarketConstraints_;
    std::map<std::string, std::vector<std::string>> regionalPreferences_;
    
    void initializeMarketConstraints();
    std::vector<std::string> suggestLocalIngredients(
        const std::string& category);
    std::vector<std::string> suggestPackagingForIndianMarket();
    double calculatePriceSensitivity(const std::string& region);
    std::vector<std::string> identifyCulturalFactors(
        const std::string& region);
};

} // namespace Recommendation
} // namespace ConsumerAI
