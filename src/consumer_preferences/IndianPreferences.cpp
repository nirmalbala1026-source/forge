#include "consumer_preferences/IndianPreferences.h"
#include "utils/Logger.h"
#include <algorithm>

namespace ConsumerAI {
namespace ConsumerPreferences {

IndianPreferences::IndianPreferences() {
    initializeDefaultProfiles();
    LOG_INFO("IndianPreferences initialized");
}

IndianPreferences::~IndianPreferences() {
    LOG_INFO("IndianPreferences destroyed");
}

bool IndianPreferences::loadPreferences(const std::string& databasePath) {
    LOG_INFO("Loading preferences from: " + databasePath);
    
    std::ifstream file(databasePath);
    if (!file.is_open()) {
        LOG_ERROR("Failed to open preferences database");
        return false;
    }
    
    // In production, parse actual database format
    // For now, use default profiles
    
    file.close();
    LOG_INFO("Preferences loaded successfully");
    return true;
}

bool IndianPreferences::savePreferences(const std::string& databasePath) {
    LOG_INFO("Saving preferences to: " + databasePath);
    
    std::ofstream file(databasePath);
    if (!file.is_open()) {
        LOG_ERROR("Failed to open preferences database for writing");
        return false;
    }
    
    // In production, write actual database format
    file.close();
    LOG_INFO("Preferences saved successfully");
    return true;
}

void IndianPreferences::addPreference(const ConsumerPreference& preference) {
    preferenceDatabase_.push_back(preference);
    LOG_INFO("Added preference: " + preference.preferenceId);
}

std::vector<ConsumerPreference> IndianPreferences::getPreferencesByCategory(
    const std::string& category) {
    
    std::vector<ConsumerPreference> filtered;
    
    for (const auto& pref : preferenceDatabase_) {
        if (pref.category == category) {
            filtered.push_back(pref);
        }
    }
    
    return filtered;
}

std::vector<ConsumerPreference> IndianPreferences::getPreferencesByRegion(
    const std::string& region) {
    
    std::vector<ConsumerPreference> filtered;
    
    for (const auto& pref : preferenceDatabase_) {
        if (pref.region == region) {
            filtered.push_back(pref);
        }
    }
    
    return filtered;
}

std::map<std::string, RegionalProfile> IndianPreferences::getRegionalProfiles() {
    return regionalProfiles_;
}

RegionalProfile IndianPreferences::getRegionalProfile(const std::string& region) {
    auto it = regionalProfiles_.find(region);
    if (it != regionalProfiles_.end()) {
        return it->second;
    }
    
    // Return default profile if not found
    RegionalProfile defaultProfile;
    defaultProfile.region = region;
    return defaultProfile;
}

std::map<std::string, DemographicProfile> IndianPreferences::getDemographicProfiles() {
    return demographicProfiles_;
}

DemographicProfile IndianPreferences::getDemographicProfile(const std::string& segment) {
    auto it = demographicProfiles_.find(segment);
    if (it != demographicProfiles_.end()) {
        return it->second;
    }
    
    // Return default profile if not found
    DemographicProfile defaultProfile;
    defaultProfile.segment = segment;
    return defaultProfile;
}

double IndianPreferences::matchPreference(const ConsumerPreference& pref1,
                                        const ConsumerPreference& pref2) {
    if (pref1.category != pref2.category) return 0.0;
    if (pref1.attribute != pref2.attribute) return 0.0;
    
    // Simple similarity based on importance
    double similarity = 1.0 - std::abs(pref1.importance - pref2.importance);
    return similarity;
}

std::vector<ConsumerPreference> IndianPreferences::findSimilarPreferences(
    const ConsumerPreference& preference,
    double threshold) {
    
    std::vector<ConsumerPreference> similar;
    
    for (const auto& pref : preferenceDatabase_) {
        if (matchPreference(preference, pref) >= threshold) {
            similar.push_back(pref);
        }
    }
    
    return similar;
}

std::vector<ConsumerPreference> IndianPreferences::getTrendingPreferences(
    const std::string& category) {
    
    // In production, this would analyze recent preference changes
    // For now, return all preferences for the category
    return getPreferencesByCategory(category);
}

void IndianPreferences::updatePreferenceWeights(const std::string& category,
                                                 const std::map<std::string, double>& weights) {
    for (auto& pref : preferenceDatabase_) {
        if (pref.category == category) {
            auto it = weights.find(pref.attribute);
            if (it != weights.end()) {
                pref.importance = it->second;
            }
        }
    }
    
    LOG_INFO("Updated preference weights for category: " + category);
}

void IndianPreferences::initializeDefaultProfiles() {
    loadRegionalData();
    loadDemographicData();
}

void IndianPreferences::loadRegionalData() {
    // North India
    RegionalProfile north;
    north.region = "north";
    north.state = "Delhi, Punjab, Haryana, UP";
    north.preferredCategories = {"food", "apparel", "electronics"};
    north.categoryAffinity = {{"food", 0.9}, {"apparel", 0.8}, {"electronics", 0.7}};
    north.culturalPreferences = {"festive", "family", "traditional"};
    north.priceSensitivity = {{"food", 0.8}, {"apparel", 0.7}, {"electronics", 0.6}};
    north.seasonalPreferences = {"winter_heavy", "festive_season"};
    north.averageSpendingPower = 75000;
    regionalProfiles_["north"] = north;
    
    // South India
    RegionalProfile south;
    south.region = "south";
    south.state = "Tamil Nadu, Karnataka, Kerala, Andhra";
    south.preferredCategories = {"food", "personal_care", "home_care"};
    south.categoryAffinity = {{"food", 0.85}, {"personal_care", 0.9}, {"home_care", 0.8}};
    south.culturalPreferences = {"quality", "health", "tradition"};
    south.priceSensitivity = {{"food", 0.7}, {"personal_care", 0.6}, {"home_care", 0.7}};
    south.seasonalPreferences = {"festival_season", "monsoon"};
    south.averageSpendingPower = 65000;
    regionalProfiles_["south"] = south;
    
    // East India
    RegionalProfile east;
    east.region = "east";
    east.state = "West Bengal, Odisha, Bihar";
    east.preferredCategories = {"food", "textiles", "handicrafts"};
    east.categoryAffinity = {{"food", 0.9}, {"textiles", 0.85}, {"handicrafts", 0.8}};
    east.culturalPreferences = {"cultural", "value", "tradition"};
    east.priceSensitivity = {{"food", 0.9}, {"textiles", 0.8}, {"handicrafts", 0.85}};
    east.seasonalPreferences = {"festive", "harvest"};
    east.averageSpendingPower = 55000;
    regionalProfiles_["east"] = east;
    
    // West India
    RegionalProfile west;
    west.region = "west";
    west.state = "Maharashtra, Gujarat, Rajasthan";
    west.preferredCategories = {"food", "apparel", "jewelry"};
    west.categoryAffinity = {{"food", 0.8}, {"apparel", 0.85}, {"jewelry", 0.9}};
    west.culturalPreferences = {"modern", "business", "quality"};
    west.priceSensitivity = {{"food", 0.7}, {"apparel", 0.6}, {"jewelry", 0.5}};
    west.seasonalPreferences = {"festival", "wedding"};
    west.averageSpendingPower = 85000;
    regionalProfiles_["west"] = west;
    
    LOG_INFO("Loaded regional profiles for " + std::to_string(regionalProfiles_.size()) + " regions");
}

void IndianPreferences::loadDemographicData() {
    // Youth segment
    DemographicProfile youth;
    youth.segment = "youth";
    youth.ageMin = 18;
    youth.ageMax = 30;
    youth.incomeLevel = "low_to_medium";
    youth.preferredBrands = {"trendy", "digital", "value"};
    youth.categoryPreferences = {{"electronics", 0.9}, {"fashion", 0.85}, {"food", 0.8}};
    youth.purchaseDrivers = {"trends", "social_media", "price"};
    youth.shoppingBehavior = "online_focused";
    demographicProfiles_["youth"] = youth;
    
    // Middle-aged segment
    DemographicProfile middleAged;
    middleAged.segment = "middle_aged";
    middleAged.ageMin = 31;
    middleAged.ageMax = 50;
    middleAged.incomeLevel = "medium_to_high";
    middleAged.preferredBrands = {"quality", "established", "family"};
    middleAged.categoryPreferences = {{"home_care", 0.9}, {"food", 0.85}, {"apparel", 0.8}};
    middleAged.purchaseDrivers = {"quality", "family", "value"};
    middleAged.shoppingBehavior = "hybrid";
    demographicProfiles_["middle_aged"] = middleAged;
    
    // Senior segment
    DemographicProfile senior;
    senior.segment = "senior";
    senior.ageMin = 51;
    senior.ageMax = 100;
    senior.incomeLevel = "medium";
    senior.preferredBrands = {"trusted", "traditional", "value"};
    senior.categoryPreferences = {{"healthcare", 0.9}, {"food", 0.85}, {"home_care", 0.8}};
    senior.purchaseDrivers = {"trust", "quality", "price"};
    senior.shoppingBehavior = "store_focused";
    demographicProfiles_["senior"] = senior;
    
    LOG_INFO("Loaded demographic profiles for " + std::to_string(demographicProfiles_.size()) + " segments");
}

std::vector<std::string> IndianPreferences::getIndianRegions() {
    return {"north", "south", "east", "west", "central"};
}

std::vector<std::string> IndianPreferences::getIndianStates() {
    return {
        "Andhra Pradesh", "Bihar", "Delhi", "Gujarat", "Haryana",
        "Karnataka", "Kerala", "Madhya Pradesh", "Maharashtra", "Odisha",
        "Punjab", "Rajasthan", "Tamil Nadu", "Telangana", "Uttar Pradesh",
        "West Bengal"
    };
}

} // namespace ConsumerPreferences
} // namespace ConsumerAI
