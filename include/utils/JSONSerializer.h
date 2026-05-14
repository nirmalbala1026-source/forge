#pragma once

#include <string>
#include <vector>
#include <map>
#include <nlohmann/json.hpp>
#include "../trend_analysis/TrendDetector.h"
#include "../recommendation/InnovationEngine.h"

using json = nlohmann::json;

namespace ConsumerAI {
namespace Utils {

template<typename T>
struct PaginationWrapper {
    std::vector<T> data;
    int total;
    int page;
    int per_page;
    
    PaginationWrapper() : total(0), page(1), per_page(10) {}
    PaginationWrapper(const std::vector<T>& d, int t, int p, int pp)
        : data(d), total(t), page(p), per_page(pp) {}
};

class JSONSerializer {
public:
    // TrendSignal serialization
    static json serialize(const TrendAnalysis::TrendSignal& signal);
    static std::string serializeToString(const TrendAnalysis::TrendSignal& signal);
    
    static std::vector<json> serialize(const std::vector<TrendAnalysis::TrendSignal>& signals);
    static std::string serializeToString(const std::vector<TrendAnalysis::TrendSignal>& signals);
    
    // ProductIdea serialization
    static json serialize(const Recommendation::ProductIdea& idea);
    static std::string serializeToString(const Recommendation::ProductIdea& idea);
    
    static std::vector<json> serialize(const std::vector<Recommendation::ProductIdea>& ideas);
    static std::string serializeToString(const std::vector<Recommendation::ProductIdea>& ideas);
    
    // SegmentProfile serialization
    static json serialize(const Recommendation::SegmentProfile& segment);
    static std::string serializeToString(const Recommendation::SegmentProfile& segment);
    
    static std::vector<json> serialize(const std::vector<Recommendation::SegmentProfile>& segments);
    static std::string serializeToString(const std::vector<Recommendation::SegmentProfile>& segments);
    
    // PaginationWrapper serialization
    template<typename T>
    static json serialize(const PaginationWrapper<T>& wrapper) {
        json j;
        j["data"] = serialize(wrapper.data);
        j["total"] = wrapper.total;
        j["page"] = wrapper.page;
        j["per_page"] = wrapper.per_page;
        return j;
    }
    
    template<typename T>
    static std::string serializeToString(const PaginationWrapper<T>& wrapper) {
        return serialize(wrapper).dump();
    }
    
    // Helper methods
    static std::string generateHumanReadableSummary(const Recommendation::ProductIdea& idea);
    static std::vector<json> serializeTopFeatures(const Recommendation::SegmentProfile& segment);

private:
    // Helper for snake_case conversion
    static std::string toSnakeCase(const std::string& input);
};

} // namespace Utils
} // namespace ConsumerAI
