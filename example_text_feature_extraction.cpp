/**
 * @file example_text_feature_extraction.cpp
 * @brief Example demonstrating TextFeatureExtractor usage
 */

#include "preprocessing/TextFeatureExtractor.h"
#include "utils/Logger.h"
#include <iostream>
#include <iomanip>

using namespace ConsumerAI::Preprocessing;

/**
 * @brief Example: Extract features from review records
 */
void exampleTextFeatureExtraction() {
    LOG_INFO("========== Text Feature Extraction Example ==========");

    // Step 1: Create sample review records
    std::vector<fmcg::ReviewRecord> reviews = {
        {"R001", "PROD001", 5.0, "Excellent product, tastes amazing!", 
         "excellent product tastes amazing", fmcg::Language::English, 
         fmcg::ReviewSource::Amazon, "2024-01-15T10:00:00"},
        
        {"R002", "PROD001", 4.0, "Good quality, fresh ingredients",
         "good quality fresh ingredients", fmcg::Language::English,
         fmcg::ReviewSource::Flipkart, "2024-01-22T14:30:00"},
        
        {"R003", "PROD002", 5.0, "Love the flavor, perfect for family",
         "love flavor perfect family", fmcg::Language::English,
         fmcg::ReviewSource::BigBasket, "2024-02-05T09:15:00"},
        
        {"R004", "PROD001", 3.0, "Average taste, good packaging",
         "average taste good packaging", fmcg::Language::English,
         fmcg::ReviewSource::Amazon, "2024-02-12T11:45:00"},
        
        {"R005", "PROD003", 4.0, "Nice flavor profile amazing taste",
         "nice flavor profile amazing taste", fmcg::Language::English,
         fmcg::ReviewSource::Flipkart, "2024-02-20T13:20:00"},
    };

    // Step 2: Define keywords to track
    std::vector<std::string> keywords = {"taste", "flavor", "fresh", "quality", "amazing"};

    // Step 3: Create extractor and extract all features
    TextFeatureExtractor extractor;
    auto [tfidf, ngrams, velocity] = extractor.extractAllFeatures(reviews, keywords);

    // ═════════════════════════════════════════════════════════════════════════════
    // Display TF-IDF Results
    // ═════════════════════════════════════════════════════════════════════════════
    
    std::cout << "\n=== TF-IDF MATRIX RESULTS ===\n";
    std::cout << "Dimensions: " << tfidf.numDocs() << " docs x " << tfidf.numTerms() << " terms\n\n";
    
    std::cout << "Vocabulary (first 20 terms):\n";
    for (size_t i = 0; i < std::min((size_t)20, tfidf.term_names.size()); ++i) {
        std::cout << "  [" << std::setw(4) << i << "] " << tfidf.term_names[i] << "\n";
    }

    std::cout << "\nTF-IDF Sample Values (first 5 terms for each doc):\n";
    for (size_t doc = 0; doc < tfidf.numDocs(); ++doc) {
        std::cout << "Doc " << doc << ": ";
        int printed = 0;
        for (size_t term_idx = 0; term_idx < tfidf.term_names.size() && printed < 5; ++term_idx) {
            double val = tfidf.get(doc, tfidf.term_names[term_idx]);
            if (val > 0) {
                std::cout << tfidf.term_names[term_idx] << "="
                         << std::fixed << std::setprecision(3) << val << ", ";
                printed++;
            }
        }
        std::cout << "...\n";
    }

    // ═════════════════════════════════════════════════════════════════════════════
    // Display N-gram Results
    // ═════════════════════════════════════════════════════════════════════════════
    
    std::cout << "\n=== N-GRAM FREQUENCY RESULTS ===\n";
    std::cout << "Total Bigrams: " << ngrams.bigramCount() << "\n";
    std::cout << "Total Trigrams: " << ngrams.trigramCount() << "\n\n";
    
    std::cout << "Top Bigrams (sorted by frequency):\n";
    std::vector<std::pair<int, std::string>> bigram_list(
        ngrams.bigrams.begin(), ngrams.bigrams.end());
    std::sort(bigram_list.rbegin(), bigram_list.rend(),
        [](const auto& a, const auto& b) { return a.first < b.first; });
    
    for (size_t i = 0; i < std::min((size_t)10, bigram_list.size()); ++i) {
        std::cout << "  [" << std::setw(2) << bigram_list[i].first << "x] "
                 << bigram_list[i].second << "\n";
    }

    std::cout << "\nTop Trigrams (sorted by frequency):\n";
    std::vector<std::pair<int, std::string>> trigram_list(
        ngrams.trigrams.begin(), ngrams.trigrams.end());
    std::sort(trigram_list.rbegin(), trigram_list.rend(),
        [](const auto& a, const auto& b) { return a.first < b.first; });
    
    for (size_t i = 0; i < std::min((size_t)10, trigram_list.size()); ++i) {
        std::cout << "  [" << std::setw(2) << trigram_list[i].first << "x] "
                 << trigram_list[i].second << "\n";
    }

    // ═════════════════════════════════════════════════════════════════════════════
    // Display Keyword Velocity Results
    // ═════════════════════════════════════════════════════════════════════════════
    
    std::cout << "\n=== KEYWORD VELOCITY TRACKING ===\n";
    
    for (const auto& [keyword, weekly_data] : velocity) {
        std::cout << "\nKeyword: \"" << keyword << "\"\n";
        std::cout << "  Week  Count  Growth Rate\n";
        
        for (const auto& week_data : weekly_data) {
            std::cout << "  W" << std::setw(2) << week_data.week_number << "  "
                     << std::setw(5) << week_data.count << "  "
                     << std::fixed << std::setprecision(2) << week_data.growth_rate << "%\n";
        }
    }

    LOG_INFO("Text feature extraction example completed successfully");
}

/**
 * @brief Example: Access specific TF-IDF values
 */
void exampleAccessingTFIDFValues(const TFIDFMatrix& tfidf) {
    LOG_INFO("Accessing specific TF-IDF values...");

    std::cout << "\n=== ACCESSING SPECIFIC TF-IDF VALUES ===\n";
    
    // Look up a specific term
    std::string term_to_find = "taste";
    
    std::cout << "Finding term: \"" << term_to_find << "\"\n";
    for (size_t doc = 0; doc < tfidf.numDocs(); ++doc) {
        double val = tfidf.get(doc, term_to_find);
        if (val > 0) {
            std::cout << "  Doc " << doc << ": " << std::fixed << std::setprecision(4) << val << "\n";
        }
    }
}

/**
 * @brief Example: Sparse matrix efficiency
 */
void exampleSparseMatrixEfficiency(const TFIDFMatrix& tfidf) {
    LOG_INFO("Demonstrating sparse matrix efficiency...");

    std::cout << "\n=== SPARSE MATRIX EFFICIENCY ===\n";
    
    size_t total_potential_values = tfidf.numDocs() * tfidf.numTerms();
    size_t actual_values = 0;
    
    for (const auto& row : tfidf.rows) {
        actual_values += row.indices_values.size();
    }
    
    double sparsity = 100.0 * (1.0 - static_cast<double>(actual_values) / total_potential_values);
    
    std::cout << "Total potential values: " << total_potential_values << "\n";
    std::cout << "Actual stored values: " << actual_values << "\n";
    std::cout << "Sparsity: " << std::fixed << std::setprecision(1) << sparsity << "%\n";
    std::cout << "Memory efficiency: Dense would use ~" 
             << (total_potential_values * 8 / 1024) << " KB, "
             << "Sparse uses ~" << (actual_values * 16 / 1024) << " KB\n";
}

/**
 * @brief Example: Keyword velocity analysis
 */
void exampleKeywordVelocityAnalysis(const KeywordVelocityMap& velocity) {
    LOG_INFO("Analyzing keyword velocity trends...");

    std::cout << "\n=== KEYWORD VELOCITY ANALYSIS ===\n";
    
    for (const auto& [keyword, weekly_data] : velocity) {
        if (weekly_data.empty()) continue;
        
        int max_count = 0;
        double max_growth = -200.0;
        double avg_growth = 0.0;
        int growth_count = 0;
        
        for (const auto& data : weekly_data) {
            max_count = std::max(max_count, data.count);
            if (data.growth_rate > -200.0) {  // Skip first week (no comparison)
                max_growth = std::max(max_growth, data.growth_rate);
                avg_growth += data.growth_rate;
                growth_count++;
            }
        }
        
        if (growth_count > 0) {
            avg_growth /= growth_count;
        }
        
        std::cout << "\nKeyword: \"" << keyword << "\"\n";
        std::cout << "  Peak mentions: " << max_count << "\n";
        std::cout << "  Max week-over-week growth: " << std::fixed << std::setprecision(1) 
                 << max_growth << "%\n";
        std::cout << "  Avg week-over-week growth: " << avg_growth << "%\n";
    }
}

/**
 * @brief Example: Romanization demonstration
 */
void exampleRomanization() {
    LOG_INFO("Demonstrating romanization capability...");

    std::cout << "\n=== ROMANIZATION EXAMPLE ===\n";
    
    auto romanization_map = RomanizationMap::getInstance();
    
    // Note: These are placeholder strings since we can't easily encode Unicode chars
    std::cout << "Romanization maps Hindi and Tamil Devanagari/Tamil script to Latin.\n";
    std::cout << "This enables text processing and n-gram extraction on\n";
    std::cout << "transliterated text for better keyword matching.\n";
    std::cout << "\nExample romanizations:\n";
    std::cout << "  - Hindi consonants: ka, kha, ga, gha, cha, etc.\n";
    std::cout << "  - Tamil consonants: ka, nga, cha, ta, pa, etc.\n";
    std::cout << "  - Common words automatically normalized for analysis.\n";
}

int main() {
    try {
        // Run examples
        exampleTextFeatureExtraction();
        exampleRomanization();
        
        LOG_INFO("All examples completed successfully!");
        return 0;
    } catch (const std::exception& e) {
        LOG_ERROR(std::string("Exception in example: ") + e.what());
        return 1;
    }
}
