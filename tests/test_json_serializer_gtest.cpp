#include <gtest/gtest.h>
#include "utils/JSONSerializer.h"
#include "trend_analysis/TrendDetector.h"
#include "recommendation/InnovationEngine.h"
#include <nlohmann/json.hpp>

using json = nlohmann::json;
using namespace ConsumerAI::Utils;
using namespace ConsumerAI::TrendAnalysis;
using namespace ConsumerAI::Recommendation;

class JSONSerializerTest : public ::testing::Test {
protected:
    void SetUp() override {}
    void TearDown() override {}
};

// TrendSignal Tests
TEST_F(JSONSerializerTest, SerializeEmptyTrendSignal) {
    TrendSignal signal;
    
    json j = JSONSerializer::serialize(signal);
    
    EXPECT_TRUE(j.contains("keyword"));
    EXPECT_TRUE(j.contains("growth_rate"));
    EXPECT_TRUE(j.contains("spike_detected"));
    EXPECT_TRUE(j.contains("affected_states"));
    EXPECT_TRUE(j.contains("first_detected_date"));
    EXPECT_TRUE(j.contains("confidence_score"));
    EXPECT_TRUE(j.contains("trend_type"));
    EXPECT_TRUE(j.contains("last_updated"));
    
    EXPECT_EQ(j["keyword"], "");
    EXPECT_EQ(j["growth_rate"], 0.0);
    EXPECT_FALSE(j["spike_detected"]);
    EXPECT_TRUE(j["affected_states"].empty());
    EXPECT_EQ(j["confidence_score"], 0.0);
    EXPECT_EQ(j["trend_type"], "local");
}

TEST_F(JSONSerializerTest, SerializeTrendSignalWithNullFields) {
    TrendSignal signal;
    signal.keyword = "test_trend";
    signal.first_detected_date = "";
    signal.last_updated = "";
    
    json j = JSONSerializer::serialize(signal);
    
    EXPECT_EQ(j["keyword"], "test_trend");
    EXPECT_EQ(j["first_detected_date"], "");
    EXPECT_EQ(j["last_updated"], "");
}

TEST_F(JSONSerializerTest, SerializeTrendSignalWithUnicode) {
    TrendSignal signal;
    signal.keyword = "हिंदी_trend"; // Hindi text
    signal.affected_states = {"महाराष्ट्र", "कर्नाटक"}; // Indian states in Hindi
    
    json j = JSONSerializer::serialize(signal);
    
    EXPECT_EQ(j["keyword"], "हिंदी_trend");
    EXPECT_EQ(j["affected_states"].size(), 2);
    EXPECT_EQ(j["affected_states"][0], "महाराष्ट्र");
    EXPECT_EQ(j["affected_states"][1], "कर्नाटक");
}

TEST_F(JSONSerializerTest, SerializeTrendSignalVector) {
    std::vector<TrendSignal> signals;
    
    TrendSignal signal1;
    signal1.keyword = "trend1";
    signal1.growth_rate = 0.5;
    
    TrendSignal signal2;
    signal2.keyword = "trend2";
    signal2.growth_rate = 0.8;
    
    signals.push_back(signal1);
    signals.push_back(signal2);
    
    json j = JSONSerializer::serialize(signals);
    
    EXPECT_TRUE(j.is_array());
    EXPECT_EQ(j.size(), 2);
    EXPECT_EQ(j[0]["keyword"], "trend1");
    EXPECT_EQ(j[1]["keyword"], "trend2");
}

// ProductIdea Tests
TEST_F(JSONSerializerTest, SerializeEmptyProductIdea) {
    ProductIdea idea;
    
    json j = JSONSerializer::serialize(idea);
    
    EXPECT_TRUE(j.contains("idea_id"));
    EXPECT_TRUE(j.contains("target_segment_id"));
    EXPECT_TRUE(j.contains("suggested_category"));
    EXPECT_TRUE(j.contains("key_ingredient_trend"));
    EXPECT_TRUE(j.contains("price_tier"));
    EXPECT_TRUE(j.contains("suggested_mrp_range"));
    EXPECT_TRUE(j.contains("target_states"));
    EXPECT_TRUE(j.contains("rationale_text"));
    EXPECT_TRUE(j.contains("score"));
    EXPECT_TRUE(j.contains("human_readable_summary"));
    
    EXPECT_EQ(j["idea_id"], "");
    EXPECT_EQ(j["score"], 0.0);
    EXPECT_TRUE(j["target_states"].empty());
}

TEST_F(JSONSerializerTest, SerializeProductIdeaWithNullFields) {
    ProductIdea idea;
    idea.idea_id = "IDEA_123";
    idea.target_segment_id = "";
    idea.suggested_category = "";
    
    json j = JSONSerializer::serialize(idea);
    
    EXPECT_EQ(j["idea_id"], "IDEA_123");
    EXPECT_EQ(j["target_segment_id"], "");
    EXPECT_EQ(j["suggested_category"], "");
}

TEST_F(JSONSerializerTest, SerializeProductIdeaWithUnicode) {
    ProductIdea idea;
    idea.idea_id = "IDEA_123";
    idea.suggested_category = "खाद्य_पदार्थ"; // Food in Hindi
    idea.key_ingredient_trend = "हल्दी_anti_aging"; // Turmeric in Hindi
    idea.target_states = {"महाराष्ट्र", "तमिलनाडु", "केरल"};
    idea.rationale_text = "यह उत्पाद भारतीय बाजार के लिए है";
    
    json j = JSONSerializer::serialize(idea);
    
    EXPECT_EQ(j["suggested_category"], "खाद्य_पदार्थ");
    EXPECT_EQ(j["key_ingredient_trend"], "हल्दी_anti_aging");
    EXPECT_EQ(j["target_states"].size(), 3);
    EXPECT_EQ(j["target_states"][0], "महाराष्ट्र");
    EXPECT_EQ(j["rationale_text"], "यह उत्पाद भारतीय बाजार के लिए है");
    
    // Check human_readable_summary contains Unicode
    std::string summary = j["human_readable_summary"];
    EXPECT_TRUE(summary.find("खाद्य_पदार्थ") != std::string::npos);
}

TEST_F(JSONSerializerTest, SerializeProductIdeaMRPRange) {
    ProductIdea idea;
    idea.suggested_mrp_range = {50.0, 100.0};
    
    json j = JSONSerializer::serialize(idea);
    
    EXPECT_TRUE(j["suggested_mrp_range"].contains("min"));
    EXPECT_TRUE(j["suggested_mrp_range"].contains("max"));
    EXPECT_EQ(j["suggested_mrp_range"]["min"], 50.0);
    EXPECT_EQ(j["suggested_mrp_range"]["max"], 100.0);
}

TEST_F(JSONSerializerTest, SerializeProductIdeaHumanReadableSummary) {
    ProductIdea idea;
    idea.idea_id = "IDEA_123";
    idea.suggested_category = "personal_care";
    idea.target_segment_id = "youth_urban";
    idea.key_ingredient_trend = "turmeric_anti_aging";
    idea.price_tier = "mid";
    idea.suggested_mrp_range = {75.0, 90.0};
    idea.target_states = {"Maharashtra", "Karnataka"};
    idea.score = 0.85;
    idea.trend_source = "national_emerging";
    idea.rationale_text = "Test rationale for innovation";
    
    json j = JSONSerializer::serialize(idea);
    
    std::string summary = j["human_readable_summary"];
    EXPECT_TRUE(summary.find("💡") != std::string::npos);
    EXPECT_TRUE(summary.find("personal_care") != std::string::npos);
    EXPECT_TRUE(summary.find("youth_urban") != std::string::npos);
    EXPECT_TRUE(summary.find("turmeric_anti_aging") != std::string::npos);
    EXPECT_TRUE(summary.find("mid") != std::string::npos);
    EXPECT_TRUE(summary.find("75.00") != std::string::npos);
    EXPECT_TRUE(summary.find("90.00") != std::string::npos);
    EXPECT_TRUE(summary.find("85.00") != std::string::npos);
}

TEST_F(JSONSerializerTest, SerializeProductIdeaVector) {
    std::vector<ProductIdea> ideas;
    
    ProductIdea idea1;
    idea1.idea_id = "IDEA_1";
    idea1.score = 0.7;
    
    ProductIdea idea2;
    idea2.idea_id = "IDEA_2";
    idea2.score = 0.9;
    
    ideas.push_back(idea1);
    ideas.push_back(idea2);
    
    json j = JSONSerializer::serialize(ideas);
    
    EXPECT_TRUE(j.is_array());
    EXPECT_EQ(j.size(), 2);
    EXPECT_EQ(j[0]["idea_id"], "IDEA_1");
    EXPECT_EQ(j[1]["idea_id"], "IDEA_2");
}

// SegmentProfile Tests
TEST_F(JSONSerializerTest, SerializeEmptySegmentProfile) {
    SegmentProfile segment;
    
    json j = JSONSerializer::serialize(segment);
    
    EXPECT_TRUE(j.contains("segment_id"));
    EXPECT_TRUE(j.contains("segment_name"));
    EXPECT_TRUE(j.contains("segment_size"));
    EXPECT_TRUE(j.contains("demographic_profile"));
    EXPECT_TRUE(j.contains("preferred_categories"));
    EXPECT_TRUE(j.contains("avg_spending_power"));
    EXPECT_TRUE(j.contains("target_states"));
    EXPECT_TRUE(j.contains("top_features"));
    
    EXPECT_EQ(j["segment_id"], "");
    EXPECT_EQ(j["segment_size"], 0.0);
    EXPECT_TRUE(j["preferred_categories"].empty());
    EXPECT_TRUE(j["target_states"].empty());
}

TEST_F(JSONSerializerTest, SerializeSegmentProfileWithNullFields) {
    SegmentProfile segment;
    segment.segment_id = "SEG_123";
    segment.segment_name = "";
    segment.demographic_profile = "";
    
    json j = JSONSerializer::serialize(segment);
    
    EXPECT_EQ(j["segment_id"], "SEG_123");
    EXPECT_EQ(j["segment_name"], "");
    EXPECT_EQ(j["demographic_profile"], "");
}

TEST_F(JSONSerializerTest, SerializeSegmentProfileWithUnicode) {
    SegmentProfile segment;
    segment.segment_id = "SEG_123";
    segment.segment_name = "शहरी_युवा"; // Urban Youth in Hindi
    segment.demographic_profile = "18-30 व्यावसायिक";
    segment.preferred_categories = {"व्यक्तिगत_देखभाल", "खाद्य"};
    segment.target_states = {"महाराष्ट्र", "गुजरात"};
    
    json j = JSONSerializer::serialize(segment);
    
    EXPECT_EQ(j["segment_name"], "शहरी_युवा");
    EXPECT_EQ(j["demographic_profile"], "18-30 व्यावसायिक");
    EXPECT_EQ(j["preferred_categories"].size(), 2);
    EXPECT_EQ(j["preferred_categories"][0], "व्यक्तिगत_देखभाल");
    EXPECT_EQ(j["target_states"][0], "महाराष्ट्र");
}

TEST_F(JSONSerializerTest, SerializeSegmentProfileTopFeatures) {
    SegmentProfile segment;
    segment.segment_id = "SEG_123";
    segment.segment_size = 25.0;
    segment.avg_spending_power = 15000;
    segment.preferred_categories = {"food", "beverages", "personal_care"};
    segment.target_states = {"Maharashtra", "Karnataka", "Delhi"};
    
    json j = JSONSerializer::serialize(segment);
    
    EXPECT_TRUE(j["top_features"].is_array());
    EXPECT_GT(j["top_features"].size(), 0);
    
    // Check for expected features
    bool hasSegmentSize = false;
    bool hasSpendingPower = false;
    bool hasCategoryCount = false;
    bool hasStateCoverage = false;
    
    for (const auto& feature : j["top_features"]) {
        if (feature["name"] == "segment_size") hasSegmentSize = true;
        if (feature["name"] == "spending_power") hasSpendingPower = true;
        if (feature["name"] == "category_count") hasCategoryCount = true;
        if (feature["name"] == "state_coverage") hasStateCoverage = true;
    }
    
    EXPECT_TRUE(hasSegmentSize);
    EXPECT_TRUE(hasSpendingPower);
    EXPECT_TRUE(hasCategoryCount);
    EXPECT_TRUE(hasStateCoverage);
}

TEST_F(JSONSerializerTest, SerializeSegmentProfileVector) {
    std::vector<SegmentProfile> segments;
    
    SegmentProfile segment1;
    segment1.segment_id = "SEG_1";
    segment1.segment_size = 25.0;
    
    SegmentProfile segment2;
    segment2.segment_id = "SEG_2";
    segment2.segment_size = 40.0;
    
    segments.push_back(segment1);
    segments.push_back(segment2);
    
    json j = JSONSerializer::serialize(segments);
    
    EXPECT_TRUE(j.is_array());
    EXPECT_EQ(j.size(), 2);
    EXPECT_EQ(j[0]["segment_id"], "SEG_1");
    EXPECT_EQ(j[1]["segment_id"], "SEG_2");
}

// PaginationWrapper Tests
TEST_F(JSONSerializerTest, SerializeEmptyPaginationWrapper) {
    PaginationWrapper<TrendSignal> wrapper;
    
    json j = JSONSerializer::serialize(wrapper);
    
    EXPECT_TRUE(j.contains("data"));
    EXPECT_TRUE(j.contains("total"));
    EXPECT_TRUE(j.contains("page"));
    EXPECT_TRUE(j.contains("per_page"));
    
    EXPECT_TRUE(j["data"].empty());
    EXPECT_EQ(j["total"], 0);
    EXPECT_EQ(j["page"], 1);
    EXPECT_EQ(j["per_page"], 10);
}

TEST_F(JSONSerializerTest, SerializePaginationWrapperWithData) {
    std::vector<TrendSignal> signals;
    TrendSignal signal;
    signal.keyword = "test_trend";
    signal.growth_rate = 0.5;
    signals.push_back(signal);
    
    PaginationWrapper<TrendSignal> wrapper(signals, 100, 1, 10);
    
    json j = JSONSerializer::serialize(wrapper);
    
    EXPECT_EQ(j["data"].size(), 1);
    EXPECT_EQ(j["data"][0]["keyword"], "test_trend");
    EXPECT_EQ(j["total"], 100);
    EXPECT_EQ(j["page"], 1);
    EXPECT_EQ(j["per_page"], 10);
}

TEST_F(JSONSerializerTest, SerializePaginationWrapperWithProductIdea) {
    std::vector<ProductIdea> ideas;
    ProductIdea idea;
    idea.idea_id = "IDEA_123";
    idea.score = 0.85;
    ideas.push_back(idea);
    
    PaginationWrapper<ProductIdea> wrapper(ideas, 50, 2, 5);
    
    json j = JSONSerializer::serialize(wrapper);
    
    EXPECT_EQ(j["data"].size(), 1);
    EXPECT_EQ(j["data"][0]["idea_id"], "IDEA_123");
    EXPECT_EQ(j["total"], 50);
    EXPECT_EQ(j["page"], 2);
    EXPECT_EQ(j["per_page"], 5);
}

TEST_F(JSONSerializerTest, SerializePaginationWrapperWithSegmentProfile) {
    std::vector<SegmentProfile> segments;
    SegmentProfile segment;
    segment.segment_id = "SEG_123";
    segment.segment_size = 25.0;
    segments.push_back(segment);
    
    PaginationWrapper<SegmentProfile> wrapper(segments, 200, 3, 20);
    
    json j = JSONSerializer::serialize(wrapper);
    
    EXPECT_EQ(j["data"].size(), 1);
    EXPECT_EQ(j["data"][0]["segment_id"], "SEG_123");
    EXPECT_EQ(j["total"], 200);
    EXPECT_EQ(j["page"], 3);
    EXPECT_EQ(j["per_page"], 20);
}

// SerializeToString Tests
TEST_F(JSONSerializerTest, SerializeTrendSignalToString) {
    TrendSignal signal;
    signal.keyword = "test_trend";
    
    std::string jsonStr = JSONSerializer::serializeToString(signal);
    
    EXPECT_FALSE(jsonStr.empty());
    EXPECT_TRUE(jsonStr.find("\"keyword\":\"test_trend\"") != std::string::npos);
}

TEST_F(JSONSerializerTest, SerializeProductIdeaToString) {
    ProductIdea idea;
    idea.idea_id = "IDEA_123";
    
    std::string jsonStr = JSONSerializer::serializeToString(idea);
    
    EXPECT_FALSE(jsonStr.empty());
    EXPECT_TRUE(jsonStr.find("\"idea_id\":\"IDEA_123\"") != std::string::npos);
}

TEST_F(JSONSerializerTest, SerializeSegmentProfileToString) {
    SegmentProfile segment;
    segment.segment_id = "SEG_123";
    
    std::string jsonStr = JSONSerializer::serializeToString(segment);
    
    EXPECT_FALSE(jsonStr.empty());
    EXPECT_TRUE(jsonStr.find("\"segment_id\":\"SEG_123\"") != std::string::npos);
}

TEST_F(JSONSerializerTest, SerializePaginationWrapperToString) {
    std::vector<TrendSignal> signals;
    TrendSignal signal;
    signal.keyword = "test";
    signals.push_back(signal);
    
    PaginationWrapper<TrendSignal> wrapper(signals, 10, 1, 5);
    
    std::string jsonStr = JSONSerializer::serializeToString(wrapper);
    
    EXPECT_FALSE(jsonStr.empty());
    EXPECT_TRUE(jsonStr.find("\"total\":10") != std::string::npos);
    EXPECT_TRUE(jsonStr.find("\"page\":1") != std::string::npos);
}

// Main function for Google Test
int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
