#pragma once

#include <string>
#include <vector>
#include <map>
#include <sqlite3.h>
#include "../trend_analysis/TrendDetector.h"

namespace ConsumerAI {
namespace Recommendation {

struct SegmentProfile {
    std::string segment_id;
    std::string segment_name;
    double segment_size; // Market size in millions
    std::string demographic_profile;
    std::vector<std::string> preferred_categories;
    double avg_spending_power;
    std::vector<std::string> target_states;
};

struct PurchaseGap {
    std::string category;
    std::string segment_id;
    double gap_magnitude; // Penetration gap (0.0 to 1.0)
    double current_penetration;
    double potential_penetration;
    std::string gap_reason;
};

struct CostMarginData {
    std::string category;
    double production_cost;
    double distribution_cost;
    double marketing_cost;
    double total_cost;
    double margin_percentage;
    double suggested_mrp_min;
    double suggested_mrp_max;
};

struct ProductIdea {
    std::string idea_id;
    std::string target_segment_id;
    std::string suggested_category;
    std::string key_ingredient_trend;
    std::string price_tier; // "economy", "mid", "premium"
    std::pair<double, double> suggested_mrp_range;
    std::vector<std::string> target_states;
    std::string rationale_text;
    double score;
    double trend_growth_score;
    double segment_size_score;
    double gap_magnitude_score;
    double margin_estimate_score;
    std::string created_timestamp;
    std::string trend_source;
    
    ProductIdea() : score(0.0), trend_growth_score(0.0), segment_size_score(0.0),
                    gap_magnitude_score(0.0), margin_estimate_score(0.0) {}
};

class InnovationEngine {
public:
    InnovationEngine();
    ~InnovationEngine();
    
    // Configuration
    void setScoringWeights(double trendWeight, double segmentWeight, 
                          double gapWeight, double marginWeight);
    void setTopIdeasCount(int count) { topIdeasCount_ = count; }
    
    // Data loading
    bool loadCostMargins(const std::string& csvPath);
    bool initializeDatabase(const std::string& dbPath);
    
    // Core generation method
    std::vector<ProductIdea> generateIdeas(
        const std::vector<TrendAnalysis::TrendSignal>& trends,
        const std::vector<SegmentProfile>& segments,
        const std::vector<PurchaseGap>& gaps);
    
    // Scoring
    double calculateIdeaScore(const ProductIdea& idea);
    double calculateMarginEstimate(const std::string& category, const std::string& priceTier);
    
    // Ranking and deduplication
    std::vector<ProductIdea> rankAndDeduplicate(const std::vector<ProductIdea>& ideas);
    
    // Persistence
    bool persistRecommendations(const std::vector<ProductIdea>& ideas);
    bool persistIdea(const ProductIdea& idea);
    
    // Query methods
    std::vector<ProductIdea> getRecommendations(const std::string& segmentId = "", int topN = 5);
    std::vector<ProductIdea> getRecommendationsByCategory(const std::string& category);
    std::vector<ProductIdea> getRecommendationsByPriceTier(const std::string& priceTier);
    std::vector<ProductIdea> getRecommendationsByState(const std::string& state);
    
    // Utility methods
    void clearOldRecommendations(int daysToKeep = 90);
    bool deleteRecommendation(const std::string& ideaId);
    std::vector<ProductIdea> getAllRecommendations();

private:
    // Scoring weights
    double trendWeight_;
    double segmentWeight_;
    double gapWeight_;
    double marginWeight_;
    
    // Configuration
    int topIdeasCount_;
    
    // Data
    std::map<std::string, CostMarginData> costMargins_;
    std::map<std::string, std::vector<std::string>> categoryToTrends_;
    
    // Database
    sqlite3* db_;
    std::string dbPath_;
    bool dbInitialized_;
    
    // Helper methods
    std::string generateIdeaId();
    std::string getCurrentTimestamp();
    std::string determinePriceTier(double segmentSpending, double cost);
    std::pair<double, double> calculateMRPRange(double cost, const std::string& priceTier);
    std::string generateRationale(const ProductIdea& idea);
    
    // Idea generation helpers
    std::vector<ProductIdea> generateIdeasForSegment(
        const SegmentProfile& segment,
        const std::vector<TrendAnalysis::TrendSignal>& trends,
        const std::vector<PurchaseGap>& segmentGaps);
    
    ProductIdea createIdeaFromTrendAndGap(
        const TrendAnalysis::TrendSignal& trend,
        const PurchaseGap& gap,
        const SegmentProfile& segment);
    
    // Database helpers
    bool createTables();
    bool upsertIdea(const ProductIdea& idea);
    std::vector<ProductIdea> queryIdeas(const std::string& whereClause = "",
                                        const std::string& orderBy = "",
                                        int limit = 0);
    
    // CSV parsing
    bool parseCostMarginsCSV(const std::string& csvPath);
    std::vector<std::string> splitCSVLine(const std::string& line);
};

} // namespace Recommendation
} // namespace ConsumerAI
