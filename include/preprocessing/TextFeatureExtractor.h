#pragma once

/**
 * @file TextFeatureExtractor.h
 * @brief Extracts text-based features from review corpus including TF-IDF,
 *        N-grams, and keyword velocity tracking.
 *
 * Supports Hindi/Tamil transliteration via romanization maps and handles
 * sparse TF-IDF matrix operations without external ML libraries.
 */

#include <string>
#include <vector>
#include <unordered_map>
#include <map>
#include <set>
#include <memory>
#include "../fmcg_intel/review_ingester.h"

namespace ConsumerAI {
namespace Preprocessing {

// ═════════════════════════════════════════════════════════════════════════════
// Sparse Matrix Representation for TF-IDF
// ═════════════════════════════════════════════════════════════════════════════

/**
 * @brief Row-major sparse matrix representation (CSR-like).
 * Each row is a document, columns are features (terms).
 */
struct SparseRow {
    std::unordered_map<int, double> indices_values;  // col_index -> value
};

struct TFIDFMatrix {
    std::vector<SparseRow> rows;           // rows = documents
    std::unordered_map<std::string, int> vocabulary;  // term -> col_index
    std::vector<std::string> term_names;   // col_index -> term (for interpretability)
    
    size_t numDocs() const { return rows.size(); }
    size_t numTerms() const { return vocabulary.size(); }
    
    // Return value at (doc_idx, term_name)
    double get(size_t doc_idx, const std::string& term) const;
};

// ═════════════════════════════════════════════════════════════════════════════
// N-gram Frequency Map
// ═════════════════════════════════════════════════════════════════════════════

struct NgramFreqMap {
    std::unordered_map<std::string, int> bigrams;   // bigram_text -> count
    std::unordered_map<std::string, int> trigrams;  // trigram_text -> count
    
    size_t bigramCount() const { return bigrams.size(); }
    size_t trigramCount() const { return trigrams.size(); }
};

// ═════════════════════════════════════════════════════════════════════════════
// Keyword Velocity Tracking
// ═════════════════════════════════════════════════════════════════════════════

/**
 * @brief Weekly keyword statistics.
 */
struct KeywordWeekData {
    int week_number;           // ISO week number
    int year;
    int count;                 // occurrences in that week
    double growth_rate;        // week-over-week growth (%); 0 for first week
};

using KeywordVelocityMap = std::unordered_map<std::string, std::vector<KeywordWeekData>>;

// ═════════════════════════════════════════════════════════════════════════════
// Romanization Map for Hindi/Tamil
// ═════════════════════════════════════════════════════════════════════════════

/**
 * @brief Hindi Devanagari to Latin romanization (IAST/simplified).
 * Maps common Hindi/Marathi characters to their phonetic Latin equivalents.
 */
class RomanizationMap {
public:
    RomanizationMap();
    
    /**
     * @brief Romanize Hindi/Tamil/Telugu text to Latin characters.
     * Non-mapped characters pass through unchanged.
     */
    std::string romanize(const std::string& text) const;
    
    /**
     * @brief Check if a character sequence is in the map.
     */
    bool hasMapping(const std::string& devanagari) const;
    
    static std::shared_ptr<RomanizationMap> getInstance();
    
private:
    std::unordered_map<std::string, std::string> devanagari_map_;
    std::unordered_map<std::string, std::string> tamil_map_;
    
    void buildDevanagariMap();
    void buildTamilMap();
};

// ═════════════════════════════════════════════════════════════════════════════
// Text Feature Extractor
// ═════════════════════════════════════════════════════════════════════════════

/**
 * @brief Comprehensive text feature extraction from review corpus.
 *
 * Produces three main outputs:
 * 1. TF-IDF matrix (sparse): min_doc_freq=5, max_features=10000
 * 2. N-gram frequency maps: bigrams and trigrams
 * 3. Keyword velocity: week-over-week tracking of given keywords
 */
class TextFeatureExtractor {
public:
    TextFeatureExtractor();
    ~TextFeatureExtractor() = default;

    /**
     * @brief Extract all text features from review records.
     *
     * @param reviews Vector of ReviewRecord objects
     * @param keywords Keyword list for velocity tracking (ingredients, flavors, etc.)
     * @return Triple of (TFIDFMatrix, NgramFreqMap, KeywordVelocityMap)
     */
    std::tuple<TFIDFMatrix, NgramFreqMap, KeywordVelocityMap> extractAllFeatures(
        const std::vector<fmcg::ReviewRecord>& reviews,
        const std::vector<std::string>& keywords);

    /**
     * @brief Extract TF-IDF matrix from review corpus.
     * 
     * @param reviews Review records
     * @param min_doc_freq Documents must appear in at least this many docs
     * @param max_features Maximum vocabulary size (most frequent retained)
     * @return TFIDFMatrix (sparse)
     */
    TFIDFMatrix extractTFIDF(
        const std::vector<fmcg::ReviewRecord>& reviews,
        int min_doc_freq = 5,
        int max_features = 10000);

    /**
     * @brief Extract n-grams (bigrams and trigrams) from reviews.
     *
     * @param reviews Review records
     * @return NgramFreqMap with bigram and trigram frequencies
     */
    NgramFreqMap extractNgrams(const std::vector<fmcg::ReviewRecord>& reviews);

    /**
     * @brief Track keyword velocity (count per week and week-over-week growth).
     *
     * @param reviews Review records with timestamps
     * @param keywords Keyword list to track
     * @return KeywordVelocityMap: keyword -> vector of weekly stats
     */
    KeywordVelocityMap trackKeywordVelocity(
        const std::vector<fmcg::ReviewRecord>& reviews,
        const std::vector<std::string>& keywords);

    /**
     * @brief Get the romanization map singleton for transliteration.
     */
    std::shared_ptr<RomanizationMap> getRomanizationMap() const {
        return romanization_map_;
    }

private:
    std::shared_ptr<RomanizationMap> romanization_map_;

    // ── TF-IDF helpers ──────────────────────────────────────────────────────

    /**
     * @brief Tokenize review text into words.
     * Handles transliteration if needed.
     */
    std::vector<std::string> tokenize(const std::string& text,
                                      fmcg::Language language) const;

    /**
     * @brief Compute document frequency (how many docs contain each term).
     */
    std::unordered_map<std::string, int> computeDocFreq(
        const std::vector<std::vector<std::string>>& all_tokens) const;

    /**
     * @brief Build vocabulary from tokens, filtering by min_doc_freq and max_features.
     */
    std::unordered_map<std::string, int> buildVocabulary(
        const std::unordered_map<std::string, int>& doc_freq,
        int min_doc_freq,
        int max_features) const;

    /**
     * @brief Compute TF (term frequency) for a single document.
     */
    std::unordered_map<std::string, double> computeTF(
        const std::vector<std::string>& tokens) const;

    /**
     * @brief Compute IDF (inverse document frequency) from all documents.
     */
    std::unordered_map<std::string, double> computeIDF(
        const std::vector<std::vector<std::string>>& all_tokens,
        const std::unordered_map<std::string, int>& vocabulary) const;

    // ── N-gram helpers ──────────────────────────────────────────────────────

    /**
     * @brief Extract bigrams from tokenized text.
     */
    std::vector<std::string> extractBigrams(
        const std::vector<std::string>& tokens) const;

    /**
     * @brief Extract trigrams from tokenized text.
     */
    std::vector<std::string> extractTrigrams(
        const std::vector<std::string>& tokens) const;

    // ── Keyword velocity helpers ────────────────────────────────────────────

    /**
     * @brief Extract ISO 8601 week number from timestamp.
     * @return (year, week_number)
     */
    std::pair<int, int> extractWeek(const std::string& timestamp) const;

    /**
     * @brief Check if text contains keyword (case-insensitive).
     */
    bool containsKeyword(const std::string& text,
                        const std::string& keyword) const;

    /**
     * @brief Compute week-over-week growth rate (%).
     */
    double computeGrowthRate(int current_count, int previous_count) const;
};

} // namespace Preprocessing
} // namespace ConsumerAI
