#pragma once

#include <string>
#include <vector>
#include <map>
#include "IndianPreferences.h"

namespace ConsumerAI {
namespace ConsumerPreferences {

struct RegionalInsight {
    std::string region;
    std::string insightType;
    std::string description;
    double confidence;
    std::vector<std::string> supportingData;
    std::string actionableRecommendation;
};

struct CulturalFactor {
    std::string factorName;
    std::string description;
    std::vector<std::string> affectedCategories;
    double influenceLevel;
    std::vector<std::string> regions;
};

class RegionalAnalyzer {
public:
    RegionalAnalyzer();
    ~RegionalAnalyzer();

    // Regional analysis
    std::vector<RegionalInsight> analyzeRegion(const std::string& region);
    std::map<std::string, std::vector<RegionalInsight>> analyzeAllRegions();
    
    // Cultural analysis
    std::vector<CulturalFactor> identifyCulturalFactors(
        const std::string& region);
    std::map<std::string, std::vector<CulturalFactor>> 
        analyzeCulturalFactorsAcrossIndia();
    
    // Cross-regional comparison
    std::map<std::string, double> compareRegions(
        const std::string& region1,
        const std::string& region2);
    std::vector<std::string> findRegionalClusters(
        const std::map<std::string, RegionalProfile>& profiles);
    
    // Market opportunity analysis
    std::vector<std::string> identifyRegionalOpportunities(
        const std::string& region);
    std::map<std::string, double> calculateMarketPotential(
        const std::string& region,
        const std::string& category);

private:
    std::map<std::string, std::vector<CulturalFactor>> culturalDatabase_;
    
    void initializeCulturalDatabase();
    std::vector<std::string> getNorthIndianStates();
    std::vector<std::string> getSouthIndianStates();
    std::vector<std::string> getEastIndianStates();
    std::vector<std::string> getWestIndianStates();
    std::vector<std::string> getCentralIndianStates();
    
    double calculateCulturalAlignment(const std::string& region,
                                      const CulturalFactor& factor);
    std::vector<RegionalInsight> generateInsightsFromPreferences(
        const RegionalProfile& profile);
};

} // namespace ConsumerPreferences
} // namespace ConsumerAI
