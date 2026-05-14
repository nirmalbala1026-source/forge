#include "utils/JSONSerializer.h"
#include "utils/Logger.h"
#include <sstream>
#include <algorithm>

namespace ConsumerAI {
namespace Utils {

// TrendSignal serialization
json JSONSerializer::serialize(const TrendAnalysis::TrendSignal& signal) {
    json j;
    j["keyword"] = signal.keyword;
    j["growth_rate"] = signal.growth_rate;
    j["spike_detected"] = signal.spike_detected;
    j["affected_states"] = signal.affected_states;
    j["first_detected_date"] = signal.first_detected_date;
    j["confidence_score"] = signal.confidence_score;
    j["trend_type"] = signal.trend_type;
    j["last_updated"] = signal.last_updated;
    return j;
}

std::string JSONSerializer::serializeToString(const TrendAnalysis::TrendSignal& signal) {
    return serialize(signal).dump();
}

std::vector<json> JSONSerializer::serialize(const std::vector<TrendAnalysis::TrendSignal>& signals) {
    std::vector<json> result;
    for (const auto& signal : signals) {
        result.push_back(serialize(signal));
    }
    return result;
}

std::string JSONSerializer::serializeToString(const std::vector<TrendAnalysis::TrendSignal>& signals) {
    json j = serialize(signals);
    return j.dump();
}

// ProductIdea serialization
json JSONSerializer::serialize(const Recommendation::ProductIdea& idea) {
    json j;
    j["idea_id"] = idea.idea_id;
    j["target_segment_id"] = idea.target_segment_id;
    j["suggested_category"] = idea.suggested_category;
    j["key_ingredient_trend"] = idea.key_ingredient_trend;
    j["price_tier"] = idea.price_tier;
    j["suggested_mrp_range"] = {
        {"min", idea.suggested_mrp_range.first},
        {"max", idea.suggested_mrp_range.second}
    };
    j["target_states"] = idea.target_states;
    j["rationale_text"] = idea.rationale_text;
    j["score"] = idea.score;
    j["trend_growth_score"] = idea.trend_growth_score;
    j["segment_size_score"] = idea.segment_size_score;
    j["gap_magnitude_score"] = idea.gap_magnitude_score;
    j["margin_estimate_score"] = idea.margin_estimate_score;
    j["created_timestamp"] = idea.created_timestamp;
    j["trend_source"] = idea.trend_source;
    j["human_readable_summary"] = generateHumanReadableSummary(idea);
    return j;
}

std::string JSONSerializer::serializeToString(const Recommendation::ProductIdea& idea) {
    return serialize(idea).dump();
}

std::vector<json> JSONSerializer::serialize(const std::vector<Recommendation::ProductIdea>& ideas) {
    std::vector<json> result;
    for (const auto& idea : ideas) {
        result.push_back(serialize(idea));
    }
    return result;
}

std::string JSONSerializer::serializeToString(const std::vector<Recommendation::ProductIdea>& ideas) {
    json j = serialize(ideas);
    return j.dump();
}

// SegmentProfile serialization
json JSONSerializer::serialize(const Recommendation::SegmentProfile& segment) {
    json j;
    j["segment_id"] = segment.segment_id;
    j["segment_name"] = segment.segment_name;
    j["segment_size"] = segment.segment_size;
    j["demographic_profile"] = segment.demographic_profile;
    j["preferred_categories"] = segment.preferred_categories;
    j["avg_spending_power"] = segment.avg_spending_power;
    j["target_states"] = segment.target_states;
    j["top_features"] = serializeTopFeatures(segment);
    return j;
}

std::string JSONSerializer::serializeToString(const Recommendation::SegmentProfile& segment) {
    return serialize(segment).dump();
}

std::vector<json> JSONSerializer::serialize(const std::vector<Recommendation::SegmentProfile>& segments) {
    std::vector<json> result;
    for (const auto& segment : segments) {
        result.push_back(serialize(segment));
    }
    return result;
}

std::string JSONSerializer::serializeToString(const std::vector<Recommendation::SegmentProfile>& segments) {
    json j = serialize(segments);
    return j.dump();
}

// Helper methods
std::string JSONSerializer::generateHumanReadableSummary(const Recommendation::ProductIdea& idea) {
    std::stringstream ss;
    
    // Template-based summary from rationale
    ss << "💡 Innovation Opportunity: " << idea.suggested_category << " for " << idea.target_segment_id << "\n";
    ss << "📊 Trend Leveraged: " << idea.key_ingredient_trend << " (" << idea.trend_source << ")\n";
    ss << "💰 Price Strategy: " << idea.price_tier << " tier (₹" 
       << std::fixed << std::setprecision(2) << idea.suggested_mrp_range.first 
       << " - ₹" << idea.suggested_mrp_range.second << ")\n";
    ss << "🎯 Target States: ";
    for (size_t i = 0; i < idea.target_states.size(); ++i) {
        ss << idea.target_states[i];
        if (i < idea.target_states.size() - 1) ss << ", ";
    }
    ss << "\n";
    ss << "⭐ Overall Score: " << std::fixed << std::setprecision(2) << (idea.score * 100) << "/100\n";
    ss << "📝 Rationale: " << idea.rationale_text;
    
    return ss.str();
}

std::vector<json> JSONSerializer::serializeTopFeatures(const Recommendation::SegmentProfile& segment) {
    std::vector<json> features;
    
    // Generate synthetic top features based on segment data
    features.push_back({
        {"name", "segment_size"},
        {"value", segment.segment_size}
    });
    
    features.push_back({
        {"name", "spending_power"},
        {"value", segment.avg_spending_power}
    });
    
    features.push_back({
        {"name", "category_count"},
        {"value", static_cast<int>(segment.preferred_categories.size())}
    });
    
    features.push_back({
        {"name", "state_coverage"},
        {"value", static_cast<int>(segment.target_states.size())}
    });
    
    return features;
}

std::string JSONSerializer::toSnakeCase(const std::string& input) {
    std::string result;
    for (char c : input) {
        if (c == ' ') {
            result += '_';
        } else if (std::isupper(c)) {
            if (!result.empty()) {
                result += '_';
            }
            result += std::tolower(c);
        } else {
            result += c;
        }
    }
    return result;
}

} // namespace Utils
} // namespace ConsumerAI
