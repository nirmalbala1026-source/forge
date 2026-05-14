#include "recommendation/RecommendationEngine.h"
#include "recommendation/ProductInnovator.h"
#include "consumer_preferences/IndianPreferences.h"
#include "trend_analysis/TrendAnalyzer.h"
#include <cassert>

void test_recommendation() {
    using namespace ConsumerAI::Recommendation;
    using namespace ConsumerAI::ConsumerPreferences;
    using namespace ConsumerAI::TrendAnalysis;
    
    // Test Recommendation Engine
    RecommendationEngine engine;
    engine.setRecommendationStrategy("hybrid");
    engine.setDiversityFactor(0.3);
    
    // Create sample trends
    std::vector<Trend> trends;
    Trend trend;
    trend.category = "food";
    trend.direction = "upward";
    trend.strength = 0.8;
    trend.confidence = 0.75;
    trends.push_back(trend);
    
    // Create sample preferences
    std::vector<ConsumerPreference> preferences;
    
    // Test recommendation generation
    auto recommendations = engine.generateRecommendations(trends, preferences);
    assert(recommendations.size() > 0);
    
    // Test innovation suggestions
    auto innovations = engine.suggestInnovations(trends, preferences);
    assert(innovations.size() > 0);
    
    // Test Product Innovator
    ProductInnovator innovator;
    auto concepts = innovator.generateProductConcepts(trends, preferences);
    assert(concepts.size() > 0);
    
    // Test Indian Preferences
    IndianPreferences indianPrefs;
    auto regionalProfile = indianPrefs.getRegionalProfile("north");
    assert(regionalProfile.region == "north");
    
    auto demographicProfile = indianPrefs.getDemographicProfile("youth");
    assert(demographicProfile.segment == "youth");
    
    std::cout << "Recommendation tests completed" << std::endl;
}
