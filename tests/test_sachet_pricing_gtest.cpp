#include <gtest/gtest.h>
#include "pricing/SachetPricingModel.h"
#include "recommendation/InnovationEngine.h"
#include <fstream>
#include <filesystem>

using namespace ConsumerAI::Pricing;
using namespace ConsumerAI::Recommendation;

class SachetPricingModelTest : public ::testing::Test {
protected:
    std::string affordabilityPath = "test_rural_affordability.csv";
    std::string elasticityPath = "test_price_elasticity.csv";
    
    void SetUp() override {
        // Create test affordability data
        std::string affordabilityCsv = "state,district,median_hh_income,avg_transaction_size\n"
                                       "TestState,District1,15000,75\n"
                                       "TestState,District2,14000,70\n"
                                       "TestState,District3,16000,80\n"
                                       "OtherState,DistrictA,20000,100\n"
                                       "OtherState,DistrictB,22000,110\n";
        
        std::ofstream affFile(affordabilityPath);
        affFile << affordabilityCsv;
        affFile.close();
        
        // Create test elasticity data
        std::string elasticityCsv = "category,tier,elasticity_coefficient,base_price\n"
                                  "food,economy,-2.2,25\n"
                                  "food,mid,-1.6,50\n"
                                  "food,premium,-1.0,100\n"
                                  "personal_care,economy,-2.3,20\n"
                                  "personal_care,mid,-1.7,40\n"
                                  "apparel,economy,-2.8,50\n"
                                  "apparel,mid,-2.0,100\n";
        
        std::ofstream elasFile(elasticityPath);
        elasFile << elasticityCsv;
        elasFile.close();
    }
    
    void TearDown() override {
        if (std::filesystem::exists(affordabilityPath)) {
            std::filesystem::remove(affordabilityPath);
        }
        if (std::filesystem::exists(elasticityPath)) {
            std::filesystem::remove(elasticityPath);
        }
    }
};

// Initialization Tests
TEST_F(SachetPricingModelTest, DefaultConstruction) {
    SachetPricingModel model;
    EXPECT_FALSE(model.hasAffordabilityData());
    EXPECT_FALSE(model.hasElasticityData());
    EXPECT_EQ(model.getAffordabilityRecordCount(), 0);
    EXPECT_EQ(model.getElasticityRecordCount(), 0);
}

// Data Loading Tests
TEST_F(SachetPricingModelTest, LoadAffordabilityData) {
    SachetPricingModel model;
    EXPECT_TRUE(model.loadAffordabilityData(affordabilityPath));
    EXPECT_TRUE(model.hasAffordabilityData());
    EXPECT_EQ(model.getAffordabilityRecordCount(), 5);
    
    std::vector<std::string> states = model.getAvailableStates();
    EXPECT_EQ(states.size(), 2);
}

TEST_F(SachetPricingModelTest, LoadAffordabilityDataInvalidPath) {
    SachetPricingModel model;
    EXPECT_FALSE(model.loadAffordabilityData("nonexistent.csv"));
    EXPECT_FALSE(model.hasAffordabilityData());
}

TEST_F(SachetPricingModelTest, LoadPriceElasticity) {
    SachetPricingModel model;
    EXPECT_TRUE(model.loadPriceElasticity(elasticityPath));
    EXPECT_TRUE(model.hasElasticityData());
    EXPECT_EQ(model.getElasticityRecordCount(), 7);
}

TEST_F(SachetPricingModelTest, LoadPriceElasticityInvalidPath) {
    SachetPricingModel model;
    EXPECT_FALSE(model.loadPriceElasticity("nonexistent.csv"));
    EXPECT_FALSE(model.hasElasticityData());
}

// Affordability Data Access Tests
TEST_F(SachetPricingModelTest, GetDistrictsForState) {
    SachetPricingModel model;
    model.loadAffordabilityData(affordabilityPath);
    
    std::vector<std::string> districts = model.getDistrictsForState("TestState");
    EXPECT_EQ(districts.size(), 3);
}

TEST_F(SachetPricingModelTest, GetAffordabilityData) {
    SachetPricingModel model;
    model.loadAffordabilityData(affordabilityPath);
    
    AffordabilityData data = model.getAffordabilityData("TestState", "District1");
    EXPECT_EQ(data.state, "TestState");
    EXPECT_EQ(data.district, "District1");
    EXPECT_DOUBLE_EQ(data.median_hh_income, 15000.0);
}

TEST_F(SachetPricingModelTest, GetAggregatedAffordabilityData) {
    SachetPricingModel model;
    model.loadAffordabilityData(affordabilityPath);
    
    AffordabilityData data = model.getAffordabilityData("TestState", "");
    EXPECT_EQ(data.state, "TestState");
    EXPECT_EQ(data.district, "aggregated");
    EXPECT_GT(data.median_hh_income, 0.0); // Should be average of 15000, 14000, 16000
}

// Tier Configuration Tests
TEST_F(SachetPricingModelTest, GetAffordabilityCeiling) {
    SachetPricingModel model;
    model.loadAffordabilityData(affordabilityPath);
    
    double ceiling = model.getAffordabilityCeiling("TestState", "economy");
    EXPECT_GT(ceiling, 0.0); // Should be 3% of median income
}

TEST_F(SachetPricingModelTest, SetTierConfig) {
    SachetPricingModel model;
    
    TierConfig config;
    config.tier_name = "custom";
    config.max_affordability_pct = 0.07;
    config.min_margin_pct = 0.20;
    
    model.setTierConfig("custom", config);
    
    double ceiling = model.getAffordabilityCeiling("TestState", "custom");
    // Should not crash even without affordability data
}

// Elasticity Calculation Tests
TEST_F(SachetPricingModelTest, GetElasticityCoefficient) {
    SachetPricingModel model;
    model.loadPriceElasticity(elasticityPath);
    
    double elasticity = model.getElasticityCoefficient("food", "economy");
    EXPECT_DOUBLE_EQ(elasticity, -2.2);
}

TEST_F(SachetPricingModelTest, GetElasticityCoefficientDefault) {
    SachetPricingModel model;
    // Without loading elasticity data
    
    double economy = model.getElasticityCoefficient("unknown", "economy");
    EXPECT_DOUBLE_EQ(economy, -2.0); // Default for economy
    
    double mid = model.getElasticityCoefficient("unknown", "mid");
    EXPECT_DOUBLE_EQ(mid, -1.5); // Default for mid
    
    double premium = model.getElasticityCoefficient("unknown", "premium");
    EXPECT_DOUBLE_EQ(premium, -0.8); // Default for premium
}

// Formula Tests
TEST_F(SachetPricingModelTest, CalculateDeltaDemand) {
    SachetPricingModel model;
    
    // Formula: delta_demand = elasticity × (delta_price / base_price)
    double deltaDemand = model.calculateDeltaDemand(-2.0, 10.0, 100.0);
    EXPECT_DOUBLE_EQ(deltaDemand, -0.2); // -2.0 × (10/100)
}

TEST_F(SachetPricingModelTest, CalculateVolumeMarginScore) {
    SachetPricingModel model;
    
    double score = model.calculateVolumeMarginScore(100.0, 50.0, 0.25);
    // Revenue = 100 × 50 = 5000
    // Margin = 5000 × 0.25 = 1250
    // Score = 100 × 1250 = 125000
    EXPECT_DOUBLE_EQ(score, 125000.0);
}

// Optimal Price Point Tests
TEST_F(SachetPricingModelTest, ComputeOptimalPricePoint) {
    SachetPricingModel model;
    model.loadAffordabilityData(affordabilityPath);
    model.loadPriceElasticity(elasticityPath);
    
    PricePoint pricePoint = model.computeOptimalPricePoint("food", "economy", "TestState");
    
    EXPECT_GT(pricePoint.mrp, 0.0);
    EXPECT_GT(pricePoint.pack_size_ml_or_g, 0.0);
    EXPECT_GT(pricePoint.expected_units_per_hh_per_month, 0.0);
    EXPECT_GT(pricePoint.volume_optimization_score, 0.0);
    EXPECT_EQ(pricePoint.tier, "economy");
}

TEST_F(SachetPricingModelTest, ComputeOptimalPricePointUnknownTier) {
    SachetPricingModel model;
    model.loadAffordabilityData(affordabilityPath);
    model.loadPriceElasticity(elasticityPath);
    
    PricePoint pricePoint = model.computeOptimalPricePoint("food", "unknown", "TestState");
    
    // Should return empty result for unknown tier
    EXPECT_DOUBLE_EQ(pricePoint.mrp, 0.0);
}

TEST_F(SachetPricingModelTest, ComputeOptimalPricePointWithoutData) {
    SachetPricingModel model;
    // Without loading data
    
    PricePoint pricePoint = model.computeOptimalPricePoint("food", "economy", "TestState");
    
    // Should handle gracefully (though results may not be meaningful)
    EXPECT_GE(pricePoint.mrp, 0.0);
}

// Sachet Recommendation Tests
TEST_F(SachetPricingModelTest, GetSachetRecommendation) {
    SachetPricingModel model;
    model.loadAffordabilityData(affordabilityPath);
    model.loadPriceElasticity(elasticityPath);
    
    ProductIdea idea;
    idea.idea_id = "IDEA_123";
    idea.suggested_category = "food";
    idea.price_tier = "economy";
    idea.target_states = {"TestState"};
    
    SachetSpec spec = model.getSachetRecommendation(idea);
    
    EXPECT_GT(spec.price_inr, 0.0);
    EXPECT_GT(spec.pack_size, 0.0);
    EXPECT_FALSE(spec.pack_type.empty());
    EXPECT_FALSE(spec.rationale.empty());
    EXPECT_GE(spec.affordability_score, 0.0);
    EXPECT_LE(spec.affordability_score, 1.0);
    EXPECT_GT(spec.expected_uptake, 0.0);
    EXPECT_LE(spec.expected_uptake, 1.0);
}

TEST_F(SachetPricingModelTest, GetSachetRecommendationEmptyStates) {
    SachetPricingModel model;
    model.loadAffordabilityData(affordabilityPath);
    
    ProductIdea idea;
    idea.suggested_category = "food";
    idea.price_tier = "economy";
    idea.target_states = {}; // Empty states
    
    SachetSpec spec = model.getSachetRecommendation(idea);
    
    // Should still work with empty states
    EXPECT_GE(spec.price_inr, 0.0);
}

// Edge Case Tests
TEST_F(SachetPricingModelTest, PricePointBounds) {
    SachetPricingModel model;
    model.loadAffordabilityData(affordabilityPath);
    model.loadPriceElasticity(elasticityPath);
    
    // Test that computed prices respect tier bounds
    PricePoint economy = model.computeOptimalPricePoint("food", "economy", "TestState");
    // Economy tier should have smaller packs
    EXPECT_LE(economy.pack_size_ml_or_g, 100.0);
    
    PricePoint mid = model.computeOptimalPricePoint("food", "mid", "TestState");
    // Mid tier should have medium packs
    EXPECT_GE(mid.pack_size_ml_or_g, 50.0);
    EXPECT_LE(mid.pack_size_ml_or_g, 200.0);
}

// Pack Type Tests
TEST_F(SachetPricingModelTest, PackTypeDetermination) {
    SachetPricingModel model;
    
    // We can't directly test determinePackType, but we can infer from recommendations
    model.loadAffordabilityData(affordabilityPath);
    model.loadPriceElasticity(elasticityPath);
    
    ProductIdea idea;
    idea.suggested_category = "food";
    idea.price_tier = "economy"; // Should result in sachets
    idea.target_states = {"TestState"};
    
    SachetSpec spec = model.getSachetRecommendation(idea);
    
    // Economy tier should generally result in sachets or mini packs
    EXPECT_TRUE(spec.pack_type == "sachet" || spec.pack_type == "mini_pack" || spec.pack_type == "standard_pack");
}

// State Aggregated Data Tests
TEST_F(SachetPricingModelTest, StateAggregatedIncome) {
    SachetPricingModel model;
    model.loadAffordabilityData(affordabilityPath);
    
    AffordabilityData aggregated = model.getAffordabilityData("TestState", "");
    
    // Median should be average of 14000, 15000, 16000 = 15000
    EXPECT_DOUBLE_EQ(aggregated.median_hh_income, 15000.0);
    
    // Transaction size should be average of 70, 75, 80 = 75
    EXPECT_DOUBLE_EQ(aggregated.avg_transaction_size, 75.0);
}

int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
