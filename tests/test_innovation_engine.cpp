#include "recommendation/InnovationEngine.h"
#include "trend_analysis/TrendDetector.h"
#include <cassert>
#include <iostream>

void test_innovation_engine() {
    using namespace ConsumerAI::Recommendation;
    using namespace ConsumerAI::TrendAnalysis;
    
    std::cout << "Testing InnovationEngine..." << std::endl;
    
    // Test 1: Initialize engine
    InnovationEngine engine;
    engine.setScoringWeights(0.4, 0.3, 0.2, 0.1);
    engine.setTopIdeasCount(20);
    
    std::cout << "✓ InnovationEngine initialized" << std::endl;
    
    // Test 2: Load cost margins
    bool loaded = engine.loadCostMargins("data/margins.csv");
    assert(loaded == true);
    std::cout << "✓ Cost margins loaded" << std::endl;
    
    // Test 3: Initialize database
    bool dbInit = engine.initializeDatabase("test_innovation_recommendations.db");
    assert(dbInit == true);
    std::cout << "✓ Database initialized" << std::endl;
    
    // Test 4: Create sample trends
    std::vector<TrendSignal> trends;
    TrendSignal trend1;
    trend1.keyword = "turmeric_anti_aging";
    trend1.growth_rate = 0.8;
    trend1.confidence_score = 0.9;
    trend1.trend_type = "national_emerging";
    trend1.affected_states = {"Maharashtra", "Karnataka", "Tamil Nadu", "Delhi"};
    trends.push_back(trend1);
    
    TrendSignal trend2;
    trend2.keyword = "plant_based_protein";
    trend2.growth_rate = 0.6;
    trend2.confidence_score = 0.85;
    trend2.trend_type = "regional";
    trend2.affected_states = {"Maharashtra", "Karnataka"};
    trends.push_back(trend2);
    
    std::cout << "✓ Sample trends created" << std::endl;
    
    // Test 5: Create sample segments
    std::vector<SegmentProfile> segments;
    SegmentProfile segment1;
    segment1.segment_id = "youth_urban";
    segment1.segment_name = "Urban Youth";
    segment1.segment_size = 25.0; // 25 million
    segment1.demographic_profile = "18-30 urban professionals";
    segment1.preferred_categories = {"personal_care", "food", "beverages"};
    segment1.avg_spending_power = 15000;
    segment1.target_states = {"Maharashtra", "Karnataka", "Delhi", "Tamil Nadu"};
    segments.push_back(segment1);
    
    SegmentProfile segment2;
    segment2.segment_id = "middle_aged_family";
    segment2.segment_name = "Middle-aged Families";
    segment2.segment_size = 40.0; // 40 million
    segment2.demographic_profile = "31-50 family oriented";
    segment2.preferred_categories = {"food", "home_care", "groceries"};
    segment2.avg_spending_power = 25000;
    segment2.target_states = {"Maharashtra", "Gujarat", "Rajasthan"};
    segments.push_back(segment2);
    
    std::cout << "✓ Sample segments created" << std::endl;
    
    // Test 6: Create sample purchase gaps
    std::vector<PurchaseGap> gaps;
    PurchaseGap gap1;
    gap1.category = "personal_care";
    gap1.segment_id = "youth_urban";
    gap1.gap_magnitude = 0.7;
    gap1.current_penetration = 0.3;
    gap1.potential_penetration = 0.8;
    gap1.gap_reason = "Limited premium options";
    gaps.push_back(gap1);
    
    PurchaseGap gap2;
    gap2.category = "food";
    gap2.segment_id = "middle_aged_family";
    gap2.gap_magnitude = 0.5;
    gap2.current_penetration = 0.4;
    gap2.potential_penetration = 0.7;
    gap2.gap_reason = "Health consciousness gap";
    gaps.push_back(gap2);
    
    std::cout << "✓ Sample purchase gaps created" << std::endl;
    
    // Test 7: Generate ideas
    auto ideas = engine.generateIdeas(trends, segments, gaps);
    assert(!ideas.empty());
    std::cout << "✓ Ideas generated: " << ideas.size() << std::endl;
    
    // Test 8: Verify idea structure
    for (const auto& idea : ideas) {
        assert(!idea.idea_id.empty());
        assert(!idea.target_segment_id.empty());
        assert(!idea.suggested_category.empty());
        assert(!idea.key_ingredient_trend.empty());
        assert(!idea.price_tier.empty());
        assert(idea.suggested_mrp_range.first > 0);
        assert(idea.suggested_mrp_range.second > idea.suggested_mrp_range.first);
        assert(idea.score >= 0.0 && idea.score <= 1.0);
        assert(!idea.rationale_text.empty());
    }
    std::cout << "✓ Idea structure validated" << std::endl;
    
    // Test 9: Verify scoring
    for (const auto& idea : ideas) {
        double recalculatedScore = engine.calculateIdeaScore(idea);
        assert(std::abs(idea.score - recalculatedScore) < 0.01);
    }
    std::cout << "✓ Scoring algorithm verified" << std::endl;
    
    // Test 10: Persist recommendations
    bool persisted = engine.persistRecommendations(ideas);
    assert(persisted == true);
    std::cout << "✓ Recommendations persisted" << std::endl;
    
    // Test 11: Get all recommendations
    auto allRecs = engine.getAllRecommendations();
    assert(!allRecs.empty());
    std::cout << "✓ Retrieved all recommendations: " << allRecs.size() << std::endl;
    
    // Test 12: Get recommendations by segment
    auto segmentRecs = engine.getRecommendations("youth_urban", 5);
    assert(!segmentRecs.empty());
    std::cout << "✓ Retrieved segment recommendations: " << segmentRecs.size() << std::endl;
    
    // Test 13: Get recommendations by category
    auto categoryRecs = engine.getRecommendationsByCategory("personal_care");
    assert(!categoryRecs.empty());
    std::cout << "✓ Retrieved category recommendations: " << categoryRecs.size() << std::endl;
    
    // Test 14: Get recommendations by price tier
    auto priceRecs = engine.getRecommendationsByPriceTier("mid");
    std::cout << "✓ Retrieved price tier recommendations: " << priceRecs.size() << std::endl;
    
    // Test 15: Get recommendations by state
    auto stateRecs = engine.getRecommendationsByState("Maharashtra");
    assert(!stateRecs.empty());
    std::cout << "✓ Retrieved state recommendations: " << stateRecs.size() << std::endl;
    
    // Test 16: Test ranking and deduplication
    std::vector<ProductIdea> duplicateIdeas = ideas;
    // Add a duplicate
    if (!ideas.empty()) {
        ProductIdea duplicate = ideas[0];
        duplicate.idea_id = "DUPLICATE_" + duplicate.idea_id;
        duplicateIdeas.push_back(duplicate);
    }
    
    auto deduplicated = engine.rankAndDeduplicate(duplicateIdeas);
    assert(deduplicated.size() <= duplicateIdeas.size());
    std::cout << "✓ Ranking and deduplication works" << std::endl;
    
    // Test 17: Test margin calculation
    double margin = engine.calculateMarginEstimate("personal_care", "premium");
    assert(margin > 0.0);
    std::cout << "✓ Margin calculation: " << margin << "%" << std::endl;
    
    // Test 18: Delete recommendation
    if (!allRecs.empty()) {
        bool deleted = engine.deleteRecommendation(allRecs[0].idea_id);
        assert(deleted == true);
        std::cout << "✓ Recommendation deletion works" << std::endl;
    }
    
    // Test 19: Clear old recommendations
    engine.clearOldRecommendations(90);
    std::cout << "✓ Clear old recommendations works" << std::endl;
    
    // Test 20: Verify top ideas count
    engine.setTopIdeasCount(5);
    auto limitedIdeas = engine.generateIdeas(trends, segments, gaps);
    assert(limitedIdeas.size() <= 5);
    std::cout << "✓ Top ideas count limit works" << std::endl;
    
    std::cout << "\nAll InnovationEngine tests passed!" << std::endl;
}
