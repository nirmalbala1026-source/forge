#pragma once

#include <string>
#include <vector>
#include <map>

namespace ConsumerAI {
namespace ConsumerPreferences {

struct ConsumerPreference {
    std::string preferenceId;
    std::string category;
    std::string attribute;
    std::string value;
    double importance;
    std::string region;
    std::string demographic;
    std::string timestamp;
};

struct RegionalProfile {
    std::string region;
    std::string state;
    std::vector<std::string> preferredCategories;
    std::map<std::string, double> categoryAffinity;
    std::vector<std::string> culturalPreferences;
    std::map<std::string, double> priceSensitivity;
    std::vector<std::string> seasonalPreferences;
    double averageSpendingPower;
};

struct DemographicProfile {
    std::string segment;
    int ageMin;
    int ageMax;
    std::string incomeLevel;
    std::vector<std::string> preferredBrands;
    std::map<std::string, double> categoryPreferences;
    std::vector<std::string> purchaseDrivers;
    std::string shoppingBehavior;
};

class IndianPreferences {
public:
    IndianPreferences();
    ~IndianPreferences();

    // Preference database management
    bool loadPreferences(const std::string& databasePath);
    bool savePreferences(const std::string& databasePath);
    void addPreference(const ConsumerPreference& preference);
    std::vector<ConsumerPreference> getPreferencesByCategory(
        const std::string& category);
    std::vector<ConsumerPreference> getPreferencesByRegion(
        const std::string& region);
    
    // Regional profiles
    std::map<std::string, RegionalProfile> getRegionalProfiles();
    RegionalProfile getRegionalProfile(const std::string& region);
    
    // Demographic analysis
    std::map<std::string, DemographicProfile> getDemographicProfiles();
    DemographicProfile getDemographicProfile(const std::string& segment);
    
    // Preference matching
    double matchPreference(const ConsumerPreference& pref1,
                          const ConsumerPreference& pref2);
    std::vector<ConsumerPreference> findSimilarPreferences(
        const ConsumerPreference& preference,
        double threshold = 0.7);
    
    // Trend-aware preferences
    std::vector<ConsumerPreference> getTrendingPreferences(
        const std::string& category);
    void updatePreferenceWeights(const std::string& category,
                                 const std::map<std::string, double>& weights);

private:
    std::vector<ConsumerPreference> preferenceDatabase_;
    std::map<std::string, RegionalProfile> regionalProfiles_;
    std::map<std::string, DemographicProfile> demographicProfiles_;
    
    void initializeDefaultProfiles();
    void loadRegionalData();
    void loadDemographicData();
    std::vector<std::string> getIndianRegions();
    std::vector<std::string> getIndianStates();
};

} // namespace ConsumerPreferences
} // namespace ConsumerAI
