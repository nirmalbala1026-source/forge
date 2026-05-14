#include "recommendation/InnovationEngine.h"
#include "utils/Logger.h"
#include <algorithm>
#include <cmath>
#include <sstream>
#include <iomanip>
#include <ctime>
#include <fstream>
#include <random>

namespace ConsumerAI {
namespace Recommendation {

InnovationEngine::InnovationEngine() 
    : trendWeight_(0.4), segmentWeight_(0.3), gapWeight_(0.2), marginWeight_(0.1),
      topIdeasCount_(20), db_(nullptr), dbInitialized_(false) {
    LOG_INFO("InnovationEngine initialized");
}

InnovationEngine::~InnovationEngine() {
    if (db_) {
        sqlite3_close(db_);
    }
    LOG_INFO("InnovationEngine destroyed");
}

void InnovationEngine::setScoringWeights(double trendWeight, double segmentWeight,
                                          double gapWeight, double marginWeight) {
    trendWeight_ = trendWeight;
    segmentWeight_ = segmentWeight;
    gapWeight_ = gapWeight;
    marginWeight_ = marginWeight;
    
    LOG_INFO("Scoring weights updated - Trend: " + std::to_string(trendWeight_) +
             ", Segment: " + std::to_string(segmentWeight_) +
             ", Gap: " + std::to_string(gapWeight_) +
             ", Margin: " + std::to_string(marginWeight_));
}

bool InnovationEngine::loadCostMargins(const std::string& csvPath) {
    LOG_INFO("Loading cost margins from: " + csvPath);
    
    return parseCostMarginsCSV(csvPath);
}

bool InnovationEngine::initializeDatabase(const std::string& dbPath) {
    LOG_INFO("Initializing database: " + dbPath);
    
    dbPath_ = dbPath;
    int rc = sqlite3_open(dbPath.c_str(), &db_);
    
    if (rc != SQLITE_OK) {
        LOG_ERROR("Failed to open database: " + std::string(sqlite3_errmsg(db_)));
        return false;
    }
    
    if (!createTables()) {
        LOG_ERROR("Failed to create database tables");
        return false;
    }
    
    dbInitialized_ = true;
    LOG_INFO("Database initialized successfully");
    return true;
}

std::vector<ProductIdea> InnovationEngine::generateIdeas(
    const std::vector<TrendAnalysis::TrendSignal>& trends,
    const std::vector<SegmentProfile>& segments,
    const std::vector<PurchaseGap>& gaps) {
    
    LOG_INFO("Generating product ideas from " + std::to_string(trends.size()) + " trends, " +
             std::to_string(segments.size()) + " segments, " + std::to_string(gaps.size()) + " gaps");
    
    std::vector<ProductIdea> allIdeas;
    
    // Build category to trends mapping
    categoryToTrends_.clear();
    for (const auto& trend : trends) {
        // Extract category from keyword (simplified)
        std::string category = trend.keyword;
        size_t pos = category.find('_');
        if (pos != std::string::npos) {
            category = category.substr(0, pos);
        }
        categoryToTrends_[category].push_back(trend.keyword);
    }
    
    // Generate ideas for each segment
    for (const auto& segment : segments) {
        // Filter gaps for this segment
        std::vector<PurchaseGap> segmentGaps;
        for (const auto& gap : gaps) {
            if (gap.segment_id == segment.segment_id) {
                segmentGaps.push_back(gap);
            }
        }
        
        auto segmentIdeas = generateIdeasForSegment(segment, trends, segmentGaps);
        allIdeas.insert(allIdeas.end(), segmentIdeas.begin(), segmentIdeas.end());
    }
    
    // Score all ideas
    for (auto& idea : allIdeas) {
        idea.score = calculateIdeaScore(idea);
    }
    
    // Rank and deduplicate
    auto rankedIdeas = rankAndDeduplicate(allIdeas);
    
    // Keep only top N
    if (rankedIdeas.size() > static_cast<size_t>(topIdeasCount_)) {
        rankedIdeas.resize(topIdeasCount_);
    }
    
    LOG_INFO("Generated " + std::to_string(rankedIdeas.size()) + " product ideas");
    
    return rankedIdeas;
}

double InnovationEngine::calculateIdeaScore(const ProductIdea& idea) {
    // Normalize scores to 0-1 range
    double normalizedTrend = std::min(1.0, idea.trend_growth_score);
    double normalizedSegment = std::min(1.0, idea.segment_size_score / 100.0); // Assume max 100M
    double normalizedGap = idea.gap_magnitude_score; // Already 0-1
    double normalizedMargin = std::min(1.0, idea.margin_estimate_score / 50.0); // Assume max 50%
    
    // Weighted sum
    double score = trendWeight_ * normalizedTrend +
                   segmentWeight_ * normalizedSegment +
                   gapWeight_ * normalizedGap +
                   marginWeight_ * normalizedMargin;
    
    return score;
}

double InnovationEngine::calculateMarginEstimate(const std::string& category, 
                                                 const std::string& priceTier) {
    auto it = costMargins_.find(category);
    if (it != costMargins_.end()) {
        return it->second.margin_percentage;
    }
    
    // Default margins by price tier
    if (priceTier == "economy") return 15.0;
    if (priceTier == "mid") return 25.0;
    if (priceTier == "premium") return 35.0;
    
    return 20.0; // Default
}

std::vector<ProductIdea> InnovationEngine::rankAndDeduplicate(
    const std::vector<ProductIdea>& ideas) {
    
    LOG_INFO("Ranking and deduplicating " + std::to_string(ideas.size()) + " ideas");
    
    // Sort by score descending
    std::vector<ProductIdea> sorted = ideas;
    std::sort(sorted.begin(), sorted.end(),
              [](const ProductIdea& a, const ProductIdea& b) {
                  return a.score > b.score;
              });
    
    // Deduplicate by segment + category
    std::map<std::string, ProductIdea> uniqueIdeas;
    for (const auto& idea : sorted) {
        std::string key = idea.target_segment_id + "|" + idea.suggested_category;
        
        if (uniqueIdeas.find(key) == uniqueIdeas.end()) {
            uniqueIdeas[key] = idea;
        }
    }
    
    // Convert back to vector
    std::vector<ProductIdea> deduplicated;
    for (const auto& [key, idea] : uniqueIdeas) {
        deduplicated.push_back(idea);
    }
    
    // Sort again by score
    std::sort(deduplicated.begin(), deduplicated.end(),
              [](const ProductIdea& a, const ProductIdea& b) {
                  return a.score > b.score;
              });
    
    LOG_INFO("After deduplication: " + std::to_string(deduplicated.size()) + " unique ideas");
    
    return deduplicated;
}

bool InnovationEngine::persistRecommendations(const std::vector<ProductIdea>& ideas) {
    if (!dbInitialized_) {
        LOG_ERROR("Database not initialized");
        return false;
    }
    
    LOG_INFO("Persisting " + std::to_string(ideas.size()) + " recommendations");
    
    bool allSuccess = true;
    for (const auto& idea : ideas) {
        if (!upsertIdea(idea)) {
            allSuccess = false;
        }
    }
    
    return allSuccess;
}

bool InnovationEngine::persistIdea(const ProductIdea& idea) {
    if (!dbInitialized_) {
        LOG_ERROR("Database not initialized");
        return false;
    }
    
    LOG_INFO("Persisting idea: " + idea.idea_id);
    return upsertIdea(idea);
}

std::vector<ProductIdea> InnovationEngine::getRecommendations(const std::string& segmentId, 
                                                              int topN) {
    LOG_INFO("Getting recommendations for segment: " + segmentId + 
             ", top: " + std::to_string(topN));
    
    std::string whereClause = "";
    if (!segmentId.empty()) {
        whereClause = "WHERE target_segment_id = '" + segmentId + "'";
    }
    
    std::string orderBy = "ORDER BY score DESC";
    return queryIdeas(whereClause, orderBy, topN);
}

std::vector<ProductIdea> InnovationEngine::getRecommendationsByCategory(
    const std::string& category) {
    
    LOG_INFO("Getting recommendations for category: " + category);
    
    std::string whereClause = "WHERE suggested_category = '" + category + "'";
    std::string orderBy = "ORDER BY score DESC";
    
    return queryIdeas(whereClause, orderBy);
}

std::vector<ProductIdea> InnovationEngine::getRecommendationsByPriceTier(
    const std::string& priceTier) {
    
    LOG_INFO("Getting recommendations for price tier: " + priceTier);
    
    std::string whereClause = "WHERE price_tier = '" + priceTier + "'";
    std::string orderBy = "ORDER BY score DESC";
    
    return queryIdeas(whereClause, orderBy);
}

std::vector<ProductIdea> InnovationEngine::getRecommendationsByState(
    const std::string& state) {
    
    LOG_INFO("Getting recommendations for state: " + state);
    
    std::string whereClause = "WHERE target_states LIKE '%" + state + "%'";
    std::string orderBy = "ORDER BY score DESC";
    
    return queryIdeas(whereClause, orderBy);
}

void InnovationEngine::clearOldRecommendations(int daysToKeep) {
    if (!dbInitialized_) {
        LOG_ERROR("Database not initialized");
        return;
    }
    
    LOG_INFO("Clearing recommendations older than " + std::to_string(daysToKeep) + " days");
    
    std::string sql = "DELETE FROM innovation_recommendations WHERE created_timestamp < "
                      "datetime('now', '-' || " + std::to_string(daysToKeep) + " || ' days')";
    
    char* errMsg = nullptr;
    int rc = sqlite3_exec(db_, sql.c_str(), nullptr, nullptr, &errMsg);
    
    if (rc != SQLITE_OK) {
        LOG_ERROR("Failed to clear old recommendations: " + std::string(errMsg));
        sqlite3_free(errMsg);
    } else {
        LOG_INFO("Old recommendations cleared successfully");
    }
}

bool InnovationEngine::deleteRecommendation(const std::string& ideaId) {
    if (!dbInitialized_) {
        LOG_ERROR("Database not initialized");
        return false;
    }
    
    LOG_INFO("Deleting recommendation: " + ideaId);
    
    std::string sql = "DELETE FROM innovation_recommendations WHERE idea_id = '" + ideaId + "'";
    
    char* errMsg = nullptr;
    int rc = sqlite3_exec(db_, sql.c_str(), nullptr, nullptr, &errMsg);
    
    if (rc != SQLITE_OK) {
        LOG_ERROR("Failed to delete recommendation: " + std::string(errMsg));
        sqlite3_free(errMsg);
        return false;
    }
    
    LOG_INFO("Recommendation deleted successfully");
    return true;
}

std::vector<ProductIdea> InnovationEngine::getAllRecommendations() {
    LOG_INFO("Getting all recommendations");
    return queryIdeas("", "ORDER BY score DESC");
}

std::string InnovationEngine::generateIdeaId() {
    static std::random_device rd;
    static std::mt19937 gen(rd());
    static std::uniform_int_distribution<> dis(100000, 999999);
    
    return "IDEA_" + std::to_string(dis(gen));
}

std::string InnovationEngine::getCurrentTimestamp() {
    auto now = std::chrono::system_clock::now();
    auto time = std::chrono::system_clock::to_time_t(now);
    
    std::stringstream ss;
    ss << std::put_time(std::localtime(&time), "%Y-%m-%d %H:%M:%S");
    
    return ss.str();
}

std::string InnovationEngine::determinePriceTier(double segmentSpending, double cost) {
    double ratio = segmentSpending / (cost + 1.0);
    
    if (ratio < 1.5) return "economy";
    if (ratio < 2.5) return "mid";
    return "premium";
}

std::pair<double, double> InnovationEngine::calculateMRPRange(double cost, 
                                                              const std::string& priceTier) {
    double multiplier = 1.0;
    
    if (priceTier == "economy") multiplier = 1.3;
    else if (priceTier == "mid") multiplier = 1.6;
    else if (priceTier == "premium") multiplier = 2.2;
    
    double minMRP = cost * multiplier * 0.9;
    double maxMRP = cost * multiplier * 1.1;
    
    return {minMRP, maxMRP};
}

std::string InnovationEngine::generateRationale(const ProductIdea& idea) {
    std::stringstream ss;
    
    ss << "Product innovation for " << idea.target_segment_id << " segment. ";
    ss << "Leveraging " << idea.key_ingredient_trend << " trend with ";
    ss << idea.price_tier << " pricing strategy. ";
    ss << "Addresses purchase gap in " << idea.suggested_category << " category. ";
    ss << "Target states: ";
    for (size_t i = 0; i < idea.target_states.size(); ++i) {
        ss << idea.target_states[i];
        if (i < idea.target_states.size() - 1) ss << ", ";
    }
    
    return ss.str();
}

std::vector<ProductIdea> InnovationEngine::generateIdeasForSegment(
    const SegmentProfile& segment,
    const std::vector<TrendAnalysis::TrendSignal>& trends,
    const std::vector<PurchaseGap>& segmentGaps) {
    
    std::vector<ProductIdea> ideas;
    
    // For each gap in the segment, generate ideas based on trends
    for (const auto& gap : segmentGaps) {
        // Find matching trends for this category
        for (const auto& trend : trends) {
            // Check if trend relates to the gap category
            if (trend.keyword.find(gap.category) != std::string::npos ||
                gap.category.find(trend.keyword) != std::string::npos) {
                
                ProductIdea idea = createIdeaFromTrendAndGap(trend, gap, segment);
                ideas.push_back(idea);
            }
        }
        
        // Also generate ideas for high-growth trends even if not directly related
        for (const auto& trend : trends) {
            if (trend.growth_rate > 0.3 && trend.confidence_score > 0.6) {
                ProductIdea idea = createIdeaFromTrendAndGap(trend, gap, segment);
                idea.rationale_text = "Cross-category innovation leveraging " + 
                                    trend.keyword + " trend for " + gap.category;
                ideas.push_back(idea);
            }
        }
    }
    
    return ideas;
}

ProductIdea InnovationEngine::createIdeaFromTrendAndGap(
    const TrendAnalysis::TrendSignal& trend,
    const PurchaseGap& gap,
    const SegmentProfile& segment) {
    
    ProductIdea idea;
    idea.idea_id = generateIdeaId();
    idea.target_segment_id = segment.segment_id;
    idea.suggested_category = gap.category;
    idea.key_ingredient_trend = trend.keyword;
    idea.trend_source = trend.trend_type;
    idea.created_timestamp = getCurrentTimestamp();
    
    // Calculate component scores
    idea.trend_growth_score = trend.growth_rate * 100.0; // Convert to percentage
    idea.segment_size_score = segment.segment_size;
    idea.gap_magnitude_score = gap.gap_magnitude;
    
    // Determine price tier and MRP
    double cost = 50.0; // Default cost
    auto it = costMargins_.find(gap.category);
    if (it != costMargins_.end()) {
        cost = it->second.total_cost;
    }
    
    idea.price_tier = determinePriceTier(segment.avg_spending_power, cost);
    idea.suggested_mrp_range = calculateMRPRange(cost, idea.price_tier);
    
    // Calculate margin estimate
    idea.margin_estimate_score = calculateMarginEstimate(gap.category, idea.price_tier);
    
    // Set target states
    idea.target_states = segment.target_states;
    if (idea.target_states.empty()) {
        idea.target_states = trend.affected_states;
    }
    
    // Generate rationale
    idea.rationale_text = generateRationale(idea);
    
    return idea;
}

bool InnovationEngine::createTables() {
    const char* sql = R"(
        CREATE TABLE IF NOT EXISTS innovation_recommendations (
            idea_id TEXT PRIMARY KEY,
            target_segment_id TEXT NOT NULL,
            suggested_category TEXT NOT NULL,
            key_ingredient_trend TEXT NOT NULL,
            price_tier TEXT NOT NULL,
            suggested_mrp_min REAL NOT NULL,
            suggested_mrp_max REAL NOT NULL,
            target_states TEXT,
            rationale_text TEXT,
            score REAL NOT NULL,
            trend_growth_score REAL NOT NULL,
            segment_size_score REAL NOT NULL,
            gap_magnitude_score REAL NOT NULL,
            margin_estimate_score REAL NOT NULL,
            created_timestamp TEXT NOT NULL,
            trend_source TEXT
        );
        
        CREATE INDEX IF NOT EXISTS idx_segment ON innovation_recommendations(target_segment_id);
        CREATE INDEX IF NOT EXISTS idx_category ON innovation_recommendations(suggested_category);
        CREATE INDEX IF NOT EXISTS idx_price_tier ON innovation_recommendations(price_tier);
        CREATE INDEX IF NOT EXISTS idx_score ON innovation_recommendations(score);
        CREATE INDEX IF NOT EXISTS idx_created ON innovation_recommendations(created_timestamp);
    )";
    
    char* errMsg = nullptr;
    int rc = sqlite3_exec(db_, sql, nullptr, nullptr, &errMsg);
    
    if (rc != SQLITE_OK) {
        LOG_ERROR("Failed to create tables: " + std::string(errMsg));
        sqlite3_free(errMsg);
        return false;
    }
    
    LOG_INFO("Database tables created successfully");
    return true;
}

bool InnovationEngine::upsertIdea(const ProductIdea& idea) {
    // Serialize target states
    std::string statesStr;
    for (size_t i = 0; i < idea.target_states.size(); ++i) {
        statesStr += idea.target_states[i];
        if (i < idea.target_states.size() - 1) {
            statesStr += ",";
        }
    }
    
    std::string sql = R"(
        INSERT INTO innovation_recommendations 
        (idea_id, target_segment_id, suggested_category, key_ingredient_trend, price_tier,
         suggested_mrp_min, suggested_mrp_max, target_states, rationale_text, score,
         trend_growth_score, segment_size_score, gap_magnitude_score, margin_estimate_score,
         created_timestamp, trend_source)
        VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)
        ON CONFLICT(idea_id) 
        DO UPDATE SET 
            target_segment_id = excluded.target_segment_id,
            suggested_category = excluded.suggested_category,
            key_ingredient_trend = excluded.key_ingredient_trend,
            price_tier = excluded.price_tier,
            suggested_mrp_min = excluded.suggested_mrp_min,
            suggested_mrp_max = excluded.suggested_mrp_max,
            target_states = excluded.target_states,
            rationale_text = excluded.rationale_text,
            score = excluded.score,
            trend_growth_score = excluded.trend_growth_score,
            segment_size_score = excluded.segment_size_score,
            gap_magnitude_score = excluded.gap_magnitude_score,
            margin_estimate_score = excluded.margin_estimate_score,
            created_timestamp = excluded.created_timestamp,
            trend_source = excluded.trend_source
    )";
    
    sqlite3_stmt* stmt;
    int rc = sqlite3_prepare_v2(db_, sql.c_str(), -1, &stmt, nullptr);
    
    if (rc != SQLITE_OK) {
        LOG_ERROR("Failed to prepare statement: " + std::string(sqlite3_errmsg(db_)));
        return false;
    }
    
    sqlite3_bind_text(stmt, 1, idea.idea_id.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 2, idea.target_segment_id.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 3, idea.suggested_category.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 4, idea.key_ingredient_trend.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 5, idea.price_tier.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_double(stmt, 6, idea.suggested_mrp_range.first);
    sqlite3_bind_double(stmt, 7, idea.suggested_mrp_range.second);
    sqlite3_bind_text(stmt, 8, statesStr.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 9, idea.rationale_text.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_double(stmt, 10, idea.score);
    sqlite3_bind_double(stmt, 11, idea.trend_growth_score);
    sqlite3_bind_double(stmt, 12, idea.segment_size_score);
    sqlite3_bind_double(stmt, 13, idea.gap_magnitude_score);
    sqlite3_bind_double(stmt, 14, idea.margin_estimate_score);
    sqlite3_bind_text(stmt, 15, idea.created_timestamp.c_str(), -1, SQLITE_STATIC);
    sqlite3_bind_text(stmt, 16, idea.trend_source.c_str(), -1, SQLITE_STATIC);
    
    rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    
    if (rc != SQLITE_DONE) {
        LOG_ERROR("Failed to execute statement: " + std::string(sqlite3_errmsg(db_)));
        return false;
    }
    
    LOG_INFO("Idea upserted successfully: " + idea.idea_id);
    return true;
}

std::vector<ProductIdea> InnovationEngine::queryIdeas(const std::string& whereClause,
                                                     const std::string& orderBy,
                                                     int limit) {
    std::vector<ProductIdea> ideas;
    
    std::string sql = "SELECT idea_id, target_segment_id, suggested_category, key_ingredient_trend, "
                     "price_tier, suggested_mrp_min, suggested_mrp_max, target_states, rationale_text, "
                     "score, trend_growth_score, segment_size_score, gap_magnitude_score, "
                     "margin_estimate_score, created_timestamp, trend_source "
                     "FROM innovation_recommendations";
    
    if (!whereClause.empty()) {
        sql += " " + whereClause;
    }
    
    if (!orderBy.empty()) {
        sql += " " + orderBy;
    }
    
    if (limit > 0) {
        sql += " LIMIT " + std::to_string(limit);
    }
    
    sqlite3_stmt* stmt;
    int rc = sqlite3_prepare_v2(db_, sql.c_str(), -1, &stmt, nullptr);
    
    if (rc != SQLITE_OK) {
        LOG_ERROR("Failed to prepare query: " + std::string(sqlite3_errmsg(db_)));
        return ideas;
    }
    
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        ProductIdea idea;
        idea.idea_id = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
        idea.target_segment_id = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
        idea.suggested_category = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));
        idea.key_ingredient_trend = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 3));
        idea.price_tier = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 4));
        idea.suggested_mrp_range.first = sqlite3_column_double(stmt, 5);
        idea.suggested_mrp_range.second = sqlite3_column_double(stmt, 6);
        
        const char* statesStr = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 7));
        if (statesStr) {
            std::stringstream ss(statesStr);
            std::string state;
            while (std::getline(ss, state, ',')) {
                idea.target_states.push_back(state);
            }
        }
        
        idea.rationale_text = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 8));
        idea.score = sqlite3_column_double(stmt, 9);
        idea.trend_growth_score = sqlite3_column_double(stmt, 10);
        idea.segment_size_score = sqlite3_column_double(stmt, 11);
        idea.gap_magnitude_score = sqlite3_column_double(stmt, 12);
        idea.margin_estimate_score = sqlite3_column_double(stmt, 13);
        idea.created_timestamp = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 14));
        idea.trend_source = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 15));
        
        ideas.push_back(idea);
    }
    
    sqlite3_finalize(stmt);
    
    LOG_INFO("Query returned " + std::to_string(ideas.size()) + " ideas");
    return ideas;
}

bool InnovationEngine::parseCostMarginsCSV(const std::string& csvPath) {
    std::ifstream file(csvPath);
    if (!file.is_open()) {
        LOG_ERROR("Failed to open cost margins CSV: " + csvPath);
        return false;
    }
    
    std::string line;
    bool header = true;
    
    while (std::getline(file, line)) {
        if (header) {
            header = false;
            continue;
        }
        
        auto tokens = splitCSVLine(line);
        if (tokens.size() >= 8) {
            CostMarginData data;
            data.category = tokens[0];
            data.production_cost = std::stod(tokens[1]);
            data.distribution_cost = std::stod(tokens[2]);
            data.marketing_cost = std::stod(tokens[3]);
            data.total_cost = std::stod(tokens[4]);
            data.margin_percentage = std::stod(tokens[5]);
            data.suggested_mrp_min = std::stod(tokens[6]);
            data.suggested_mrp_max = std::stod(tokens[7]);
            
            costMargins_[data.category] = data;
        }
    }
    
    file.close();
    
    LOG_INFO("Loaded " + std::to_string(costMargins_.size()) + " cost margin entries");
    return true;
}

std::vector<std::string> InnovationEngine::splitCSVLine(const std::string& line) {
    std::vector<std::string> tokens;
    std::stringstream ss(line);
    std::string token;
    
    while (std::getline(ss, token, ',')) {
        // Remove quotes if present
        if (!token.empty() && token.front() == '"' && token.back() == '"') {
            token = token.substr(1, token.length() - 2);
        }
        tokens.push_back(token);
    }
    
    return tokens;
}

} // namespace Recommendation
} // namespace ConsumerAI
