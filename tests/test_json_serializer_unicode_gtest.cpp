#include <gtest/gtest.h>
#include <nlohmann/json.hpp>
#include "utils/JSONSerializer.h"
#include "recommendation/InnovationEngine.h"

using json = nlohmann::json;
using namespace ConsumerAI::Utils;
using namespace ConsumerAI::Recommendation;

class JSONSerializerUnicodeTest : public ::testing::Test {
protected:
    void SetUp() override {}
    void TearDown() override {}
};

TEST_F(JSONSerializerUnicodeTest, SerializeProductIdeaWithHindiName) {
    // Create ProductIdea with Unicode Hindi text
    ProductIdea idea;
    idea.idea_id = "IDEA_HINDI_001";
    idea.target_segment_id = "rural_north";
    idea.suggested_category = "खाद्य_पदार्थ"; // "Food Items" in Hindi
    idea.key_ingredient_trend = "हल्दी_anti_aging"; // "Turmeric" in Hindi + English
    idea.price_tier = "economy";
    idea.suggested_mrp_range = {15.0, 25.0};
    idea.target_states = {"उत्तर_प्रदेश", "मध्य_प्रदेश", "राजस्थान"}; // UP, MP, Rajasthan
    idea.rationale_text = "यह उत्पाद भारतीय ग्रामीण बाजार के लिए बनाया गया है"; // Product for Indian rural market
    idea.score = 0.85;
    idea.trend_growth_score = 0.40;
    idea.segment_size_score = 0.30;
    idea.gap_magnitude_score = 0.20;
    idea.margin_estimate_score = 0.10;
    idea.created_timestamp = "2024-11-15T10:30:00Z";
    idea.trend_source = "national_emerging";
    
    // Fatal check: ProductIdea must have been created with Hindi fields
    ASSERT_EQ(idea.suggested_category, "खाद्य_पदार्थ")
        << "FATAL: Hindi product name not set correctly";
    ASSERT_EQ(idea.key_ingredient_trend, "हल्दी_anti_aging")
        << "FATAL: Hindi trend name not set correctly";
    
    // Serialize to JSON
    json j = JSONSerializer::serialize(idea);
    
    // Fatal check: must produce valid JSON (non-empty, parsable)
    ASSERT_FALSE(j.is_null()) << "FATAL: Serialization produced null JSON";
    ASSERT_TRUE(j.is_object()) << "FATAL: Serialized JSON is not an object";
    
    // Fatal check: must be valid JSON when dumped to string
    std::string jsonString = j.dump();
    ASSERT_FALSE(jsonString.empty()) << "FATAL: JSON string is empty";
    
    // Verify the JSON can be re-parsed
    json reparsed;
    try {
        reparsed = json::parse(jsonString);
    } catch (const std::exception& e) {
        ASSERT_TRUE(false) << "FATAL: Serialized JSON is not valid JSON: " << e.what();
    }
    
    // Fatal check: re-parsed JSON must contain expected fields
    ASSERT_TRUE(reparsed.contains("suggested_category"))
        << "FATAL: suggested_category field missing from JSON";
    ASSERT_TRUE(reparsed.contains("key_ingredient_trend"))
        << "FATAL: key_ingredient_trend field missing from JSON";
    ASSERT_TRUE(reparsed.contains("target_states"))
        << "FATAL: target_states field missing from JSON";
    ASSERT_TRUE(reparsed.contains("rationale_text"))
        << "FATAL: rationale_text field missing from JSON";
    ASSERT_TRUE(reparsed.contains("human_readable_summary"))
        << "FATAL: human_readable_summary field missing from JSON";
}

TEST_F(JSONSerializerUnicodeTest, CorrectFieldCountInSerializedJSON) {
    ProductIdea idea;
    idea.idea_id = "IDEA_FIELDS_001";
    idea.target_segment_id = "urban_youth";
    idea.suggested_category = "पर्सनल_केयर"; // Personal Care in Hindi
    idea.key_ingredient_trend = "एलोवेरा_hydration"; // Aloe vera
    idea.price_tier = "mid";
    idea.suggested_mrp_range = {50.0, 75.0};
    idea.target_states = {"महाराष्ट्र", "कर्नाटक"}; // Maharashtra, Karnataka
    idea.rationale_text = "शहरी युवाओं के लिए प्रीमियम उत्पाद"; // Premium product for urban youth
    idea.score = 0.72;
    idea.trend_growth_score = 0.35;
    idea.segment_size_score = 0.25;
    idea.gap_magnitude_score = 0.15;
    idea.margin_estimate_score = 0.10;
    idea.created_timestamp = "2024-10-20T14:00:00Z";
    idea.trend_source = "regional";
    
    json j = JSONSerializer::serialize(idea);
    
    // Count top-level fields
    size_t fieldCount = j.size();
    
    // Fatal check: must have at least the required fields
    ASSERT_GE(fieldCount, 15)
        << "FATAL: Expected at least 15 fields in serialized ProductIdea, got " << fieldCount;
    
    // Soft check: expected field count for ProductIdea (with human_readable_summary)
    EXPECT_GE(fieldCount, 16) << "Should have at least 16 fields including human_readable_summary";
    
    // Verify specific fields exist
    std::vector<std::string> expectedFields = {
        "idea_id", "target_segment_id", "suggested_category", "key_ingredient_trend",
        "price_tier", "suggested_mrp_range", "target_states", "rationale_text",
        "score", "trend_growth_score", "segment_size_score", "gap_magnitude_score",
        "margin_estimate_score", "created_timestamp", "trend_source", "human_readable_summary"
    };
    
    for (const auto& field : expectedFields) {
        EXPECT_TRUE(j.contains(field))
            << "Expected field '" << field << "' missing from serialized JSON";
    }
    
    // Fatal check: all critical fields must be present
    for (const auto& field : expectedFields) {
        ASSERT_TRUE(j.contains(field))
            << "FATAL: Critical field '" << field << "' missing from serialized JSON";
    }
}

TEST_F(JSONSerializerUnicodeTest, HindiValuesPreservedInJSON) {
    ProductIdea idea;
    idea.suggested_category = "स्वादिष्ट_मिठाइयां"; // Delicious Sweets
    idea.rationale_text = "त्योहारों के लिए विशेष मिठाई"; // Special sweet for festivals
    idea.target_states = {"पंजाब", "हरियाणा", "दिल्ली"}; // Punjab, Haryana, Delhi
    
    json j = JSONSerializer::serialize(idea);
    
    // Fatal check: Hindi values must be preserved in JSON
    ASSERT_EQ(j["suggested_category"].get<std::string>(), "स्वादिष्ट_मिठाइयां")
        << "FATAL: Hindi suggested_category not preserved in JSON";
    
    ASSERT_EQ(j["rationale_text"].get<std::string>(), "त्योहारों के लिए विशेष मिठाई")
        << "FATAL: Hindi rationale_text not preserved in JSON";
    
    // Check target states array
    ASSERT_TRUE(j["target_states"].is_array())
        << "FATAL: target_states must be a JSON array";
    ASSERT_EQ(j["target_states"].size(), 3)
        << "FATAL: target_states must have 3 elements";
    
    EXPECT_EQ(j["target_states"][0].get<std::string>(), "पंजाब");
    EXPECT_EQ(j["target_states"][1].get<std::string>(), "हरियाणा");
    EXPECT_EQ(j["target_states"][2].get<std::string>(), "दिल्ली");
}

TEST_F(JSONSerializerUnicodeTest, MRPRangeSerializationWithUnicode) {
    ProductIdea idea;
    idea.suggested_category = "देसी_घी"; // Desi Ghee
    idea.suggested_mrp_range = {10.0, 20.0};
    
    json j = JSONSerializer::serialize(idea);
    
    ASSERT_TRUE(j.contains("suggested_mrp_range"))
        << "FATAL: suggested_mrp_range field missing";
    ASSERT_TRUE(j["suggested_mrp_range"].is_object())
        << "FATAL: suggested_mrp_range must be a JSON object";
    ASSERT_TRUE(j["suggested_mrp_range"].contains("min"))
        << "FATAL: suggested_mrp_range.min missing";
    ASSERT_TRUE(j["suggested_mrp_range"].contains("max"))
        << "FATAL: suggested_mrp_range.max missing";
    
    EXPECT_DOUBLE_EQ(j["suggested_mrp_range"]["min"], 10.0);
    EXPECT_DOUBLE_EQ(j["suggested_mrp_range"]["max"], 20.0);
}

TEST_F(JSONSerializerUnicodeTest, SerializeToStringProducesValidJSON) {
    ProductIdea idea;
    idea.idea_id = "IDEA_STRING_001";
    idea.suggested_category = "आयुर्वेदिक_शैम्पू"; // Ayurvedic Shampoo
    idea.rationale_text = "प्राकृतिक जड़ी-बूटियों से बना"; // Made from natural herbs
    
    std::string jsonStr = JSONSerializer::serializeToString(idea);
    
    // Fatal check: must produce non-empty string
    ASSERT_FALSE(jsonStr.empty()) << "FATAL: serializeToString produced empty output";
    
    // Fatal check: must be valid JSON
    json reparsed;
    try {
        reparsed = json::parse(jsonStr);
    } catch (const std::exception& e) {
        ASSERT_TRUE(false) << "FATAL: serializeToString output is not valid JSON: " << e.what();
    }
    
    // Verify values preserved
    ASSERT_EQ(reparsed["suggested_category"].get<std::string>(), "आयुर्वेदिक_शैम्पू");
    ASSERT_EQ(reparsed["rationale_text"].get<std::string>(), "प्राकृतिक जड़ी-बूटियों से बना");
    
    // Soft check: JSON string should contain UTF-8 encoded Hindi text
    EXPECT_NE(jsonStr.find("आयुर्वेदिक_शैम्पू"), std::string::npos)
        << "Hindi text should be present in JSON string";
}

TEST_F(JSONSerializerUnicodeTest, HumanReadableSummaryContainsUnicode) {
    ProductIdea idea;
    idea.suggested_category = "गुलाब_जल"; // Rose Water
    idea.target_segment_id = "beauty_conscious";
    idea.key_ingredient_trend = "गुलाब_organic";
    idea.price_tier = "premium";
    idea.suggested_mrp_range = {100.0, 150.0};
    idea.target_states = {"उत्तराखंड", "हिमाचल_प्रदेश"};
    idea.score = 0.90;
    idea.rationale_text = "प्राकृतिक सौंदर्य उत्पाद"; // Natural beauty product
    
    json j = JSONSerializer::serialize(idea);
    
    ASSERT_TRUE(j.contains("human_readable_summary"))
        << "FATAL: human_readable_summary field must exist";
    
    std::string summary = j["human_readable_summary"].get<std::string>();
    
    // Soft check: summary should contain the Hindi category name
    EXPECT_NE(summary.find("गुलाब_जल"), std::string::npos)
        << "Summary should contain Hindi product name";
    
    // Soft check: summary should not be empty
    EXPECT_FALSE(summary.empty()) << "Summary should not be empty";
}

TEST_F(JSONSerializerUnicodeTest, MixedUnicodeAndASCII) {
    ProductIdea idea;
    idea.suggested_category = "मसाला_मिक्स_500g"; // Mixed Unicode and ASCII
    idea.key_ingredient_trend = "organic_हल्दी"; // Mixed ASCII and Unicode
    idea.rationale_text = "100% pure organic spices from भारत"; // English + Hindi
    
    json j = JSONSerializer::serialize(idea);
    
    ASSERT_EQ(j["suggested_category"].get<std::string>(), "मसाला_मिक्स_500g");
    ASSERT_EQ(j["key_ingredient_trend"].get<std::string>(), "organic_हल्दी");
    ASSERT_EQ(j["rationale_text"].get<std::string>(), "100% pure organic spices from भारत");
}

TEST_F(JSONSerializerUnicodeTest, EmptyProductIdeaSerialization) {
    ProductIdea idea; // Default constructed (all empty/zero)
    
    json j = JSONSerializer::serialize(idea);
    
    // Fatal check: must still produce valid JSON
    ASSERT_TRUE(j.is_object()) << "FATAL: Empty ProductIdea must serialize to valid JSON object";
    ASSERT_GE(j.size(), 10) << "FATAL: Empty ProductIdea must have minimum required fields";
    
    // Soft check: empty fields should be empty strings, not null
    EXPECT_TRUE(j.contains("idea_id"));
    EXPECT_TRUE(j.contains("suggested_category"));
    EXPECT_TRUE(j.contains("target_states"));
}

TEST_F(JSONSerializerUnicodeTest, ComplexUnicodeInStatesArray) {
    ProductIdea idea;
    idea.target_states = {
        "जम्मू_और_कश्मीर",  // Jammu & Kashmir
        "लद्दाख",           // Ladakh
        "असम",              // Assam
        "मिज़ोरम",          // Mizoram
        "नागालैंड"          // Nagaland
    };
    
    json j = JSONSerializer::serialize(idea);
    
    ASSERT_TRUE(j["target_states"].is_array())
        << "FATAL: target_states must be a JSON array";
    ASSERT_EQ(j["target_states"].size(), 5)
        << "FATAL: target_states must have 5 elements";
    
    for (size_t i = 0; i < 5; ++i) {
        std::string state = j["target_states"][i].get<std::string>();
        EXPECT_FALSE(state.empty()) << "State " << i << " should not be empty";
    }
    
    EXPECT_EQ(j["target_states"][0].get<std::string>(), "जम्मू_और_कश्मीर");
    EXPECT_EQ(j["target_states"][3].get<std::string>(), "मिज़ोरम");
}

int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
