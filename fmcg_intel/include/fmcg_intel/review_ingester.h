#pragma once

/**
 * @file  review_ingester.h
 * @brief Batched JSON review ingester with Unicode normalization and
 *        trigram-based language detection for Indian + English languages.
 *
 * Reads reviews/*.json files, validates required fields, normalizes Unicode
 * via ICU (NFC), cleans text (lowercase + punctuation removal), detects
 * language (Hindi, Tamil, Telugu, Bengali, English), and produces a
 * vector of ReviewRecord structs.
 *
 * Unknown languages and invalid records are logged gracefully.
 */

#include <string>
#include <vector>
#include <unordered_map>
#include <nlohmann/json.hpp>

namespace fmcg {

// ═════════════════════════════════════════════════════════════════════════════
// Enums
// ═════════════════════════════════════════════════════════════════════════════

/**
 * @brief Detected language of a review's text.
 */
enum class Language : uint8_t {
    English,
    Hindi,
    Tamil,
    Telugu,
    Bengali,
    Unknown,
};

const char* language_to_string(Language lang);
Language    language_from_string(const std::string& s);

/**
 * @brief Marketplace source of the review.
 */
enum class ReviewSource : uint8_t {
    Amazon,
    Flipkart,
    BigBasket,
    Unknown,
};

const char*  review_source_to_string(ReviewSource src);
ReviewSource review_source_from_string(const std::string& s);

// ═════════════════════════════════════════════════════════════════════════════
// Data Structures
// ═════════════════════════════════════════════════════════════════════════════

/**
 * @brief A single validated, cleaned review record.
 */
struct ReviewRecord {
    std::string  review_id;
    std::string  product_id;
    double       rating;          // e.g. 1.0 – 5.0
    std::string  text;            // original text (Unicode-normalized)
    std::string  clean_text;      // lowercased, punctuation removed
    Language     language;
    ReviewSource source;
    std::string  timestamp;       // ISO-8601
};

/**
 * @brief Ingestion result with records, stats, and warnings.
 */
struct ReviewIngestResult {
    std::vector<ReviewRecord> records;
    std::size_t               files_processed  = 0;
    std::size_t               records_parsed   = 0;
    std::size_t               records_skipped  = 0;
    std::vector<std::string>  warnings;
};

// ═════════════════════════════════════════════════════════════════════════════
// Trigram-based Language Detector
// ═════════════════════════════════════════════════════════════════════════════

/**
 * @brief Simple language detector using a two-stage approach:
 *
 *   1. **Script detection** (fast path) — Unicode code-point ranges
 *      unambiguously identify Devanagari (Hindi), Tamil, Telugu, Bengali.
 *   2. **Trigram model** — for Latin-script text, compares character-trigram
 *      frequencies against pre-built English profile; also used as a
 *      tie-breaker for mixed-script text.
 */
class TrigramDetector {
public:
    TrigramDetector();

    /// Detect the most likely language of the given UTF-8 text.
    Language detect(const std::string& text) const;

    /// Extract character trigrams from a string.
    static std::unordered_map<std::string, int> extract_trigrams(const std::string& text);

private:
    /// Pre-built trigram frequency profiles per language.
    std::unordered_map<Language, std::unordered_map<std::string, double>> profiles_;

    /// Build seed profiles for each supported language.
    void build_profiles();

    /// Score text against a trigram profile (cosine-like similarity).
    double score_against(const std::unordered_map<std::string, int>& text_trigrams,
                         Language lang) const;

    /// Detect language by Unicode script code-point ranges (Indic fast path).
    Language detect_by_script(const std::string& text) const;
};

// ═════════════════════════════════════════════════════════════════════════════
// Review Ingester
// ═════════════════════════════════════════════════════════════════════════════

/**
 * @brief Reads batched JSON review files from a directory and produces
 *        cleaned, language-tagged ReviewRecord structs.
 */
class ReviewIngester {
public:
    ReviewIngester();

    /**
     * @brief Ingest all *.json files from the given directory.
     *
     * @param reviews_dir     Directory containing JSON review files.
     * @param error_log_path  Optional path for a log of skipped records.
     * @return ReviewIngestResult
     */
    ReviewIngestResult ingest(const std::string& reviews_dir,
                              const std::string& error_log_path = "") const;

    // ── Text Processing Utilities (public for unit testing) ─────────────────

    /// NFC-normalize a UTF-8 string using ICU.
    static std::string normalize_unicode(const std::string& text);

    /// Lowercase + remove punctuation (Unicode-aware).
    static std::string clean_text(const std::string& text);

    /// Parse a source string ("amazon", "flipkart", "bigbasket").
    static ReviewSource parse_source(const std::string& src);

    /// Validate that a JSON object has all required review fields.
    static bool validate_record(const nlohmann::json& j, std::string& err);

private:
    TrigramDetector detector_;

    /// Parse a single JSON object into a ReviewRecord.
    bool parse_record(const nlohmann::json& j, ReviewRecord& out,
                      std::string& err) const;
};

} // namespace fmcg
