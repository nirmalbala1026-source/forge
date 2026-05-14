#include "preprocessing/TextFeatureExtractor.h"
#include "utils/Logger.h"
#include <algorithm>
#include <numeric>
#include <cmath>
#include <sstream>
#include <cctype>
#include <regex>

namespace ConsumerAI {
namespace Preprocessing {

// ═════════════════════════════════════════════════════════════════════════════
// RomanizationMap Implementation
// ═════════════════════════════════════════════════════════════════════════════

RomanizationMap::RomanizationMap() {
    buildDevanagariMap();
    buildTamilMap();
    LOG_INFO("RomanizationMap initialized with Devanagari and Tamil mappings");
}

void RomanizationMap::buildDevanagariMap() {
    // Vowels (independent)
    devanagari_map_["अ"] = "a";
    devanagari_map_["आ"] = "aa";
    devanagari_map_["इ"] = "i";
    devanagari_map_["ई"] = "ii";
    devanagari_map_["उ"] = "u";
    devanagari_map_["ऊ"] = "uu";
    devanagari_map_["ऋ"] = "ri";
    devanagari_map_["ए"] = "e";
    devanagari_map_["ऐ"] = "ai";
    devanagari_map_["ओ"] = "o";
    devanagari_map_["औ"] = "au";
    devanagari_map_["अं"] = "am";
    devanagari_map_["अः"] = "ah";

    // Consonants with inherent 'a'
    devanagari_map_["क"] = "ka";
    devanagari_map_["ख"] = "kha";
    devanagari_map_["ग"] = "ga";
    devanagari_map_["घ"] = "gha";
    devanagari_map_["ङ"] = "nga";
    
    devanagari_map_["च"] = "cha";
    devanagari_map_["छ"] = "chha";
    devanagari_map_["ज"] = "ja";
    devanagari_map_["झ"] = "jha";
    devanagari_map_["ञ"] = "nya";
    
    devanagari_map_["ट"] = "ta";
    devanagari_map_["ठ"] = "tha";
    devanagari_map_["ड"] = "da";
    devanagari_map_["ढ"] = "dha";
    devanagari_map_["ण"] = "na";
    
    devanagari_map_["त"] = "ta";
    devanagari_map_["थ"] = "tha";
    devanagari_map_["द"] = "da";
    devanagari_map_["ध"] = "dha";
    devanagari_map_["न"] = "na";
    
    devanagari_map_["प"] = "pa";
    devanagari_map_["फ"] = "pha";
    devanagari_map_["ब"] = "ba";
    devanagari_map_["भ"] = "bha";
    devanagari_map_["म"] = "ma";
    
    devanagari_map_["य"] = "ya";
    devanagari_map_["र"] = "ra";
    devanagari_map_["ल"] = "la";
    devanagari_map_["व"] = "va";
    
    devanagari_map_["श"] = "sha";
    devanagari_map_["ष"] = "sa";
    devanagari_map_["स"] = "sa";
    devanagari_map_["ह"] = "ha";

    // Conjuncts (common ones)
    devanagari_map_["क्ष"] = "ksha";
    devanagari_map_["त्र"] = "tra";
    devanagari_map_["ज्ञ"] = "gya";
    devanagari_map_["श्र"] = "shra";
}

void RomanizationMap::buildTamilMap() {
    // Tamil consonants
    tamil_map_["க"] = "ka";
    tamil_map_["ங"] = "nga";
    tamil_map_["ச"] = "cha";
    tamil_map_["ஞ"] = "nya";
    tamil_map_["ட"] = "ta";
    tamil_map_["ண"] = "na";
    tamil_map_["த"] = "tha";
    tamil_map_["ந"] = "na";
    tamil_map_["ப"] = "pa";
    tamil_map_["ம"] = "ma";
    tamil_map_["ய"] = "ya";
    tamil_map_["ர"] = "ra";
    tamil_map_["ல"] = "la";
    tamil_map_["வ"] = "va";
    tamil_map_["ழ"] = "za";
    tamil_map_["ள"] = "la";
    tamil_map_["ற"] = "ra";
    tamil_map_["ன"] = "na";
    
    // Tamil vowels (independent)
    tamil_map_["அ"] = "a";
    tamil_map_["आ"] = "aa";
    tamil_map_["ఇ"] = "i";
    tamil_map_["ఈ"] = "ii";
    tamil_map_["உ"] = "u";
    tamil_map_["ஊ"] = "uu";
    tamil_map_["எ"] = "e";
    tamil_map_["ஐ"] = "ai";
    tamil_map_["ஒ"] = "o";
    tamil_map_["ஓ"] = "o";
    tamil_map_["ஔ"] = "au";
}

std::string RomanizationMap::romanize(const std::string& text) const {
    std::string result;
    size_t i = 0;
    
    while (i < text.length()) {
        // Try to match multi-character sequences first (for conjuncts)
        bool matched = false;
        
        // Check 4-byte UTF-8 sequences first (most conjuncts)
        if (i + 3 < text.length()) {
            std::string seq4 = text.substr(i, 4);
            if (devanagari_map_.find(seq4) != devanagari_map_.end()) {
                result += devanagari_map_.at(seq4);
                i += 4;
                matched = true;
            } else if (tamil_map_.find(seq4) != tamil_map_.end()) {
                result += tamil_map_.at(seq4);
                i += 4;
                matched = true;
            }
        }

        // Check 3-byte UTF-8 sequences
        if (!matched && i + 2 < text.length()) {
            std::string seq3 = text.substr(i, 3);
            if (devanagari_map_.find(seq3) != devanagari_map_.end()) {
                result += devanagari_map_.at(seq3);
                i += 3;
                matched = true;
            } else if (tamil_map_.find(seq3) != tamil_map_.end()) {
                result += tamil_map_.at(seq3);
                i += 3;
                matched = true;
            }
        }

        // Check 2-byte sequences
        if (!matched && i + 1 < text.length()) {
            std::string seq2 = text.substr(i, 2);
            if (devanagari_map_.find(seq2) != devanagari_map_.end()) {
                result += devanagari_map_.at(seq2);
                i += 2;
                matched = true;
            } else if (tamil_map_.find(seq2) != tamil_map_.end()) {
                result += tamil_map_.at(seq2);
                i += 2;
                matched = true;
            }
        }

        // Check 1-byte sequences (mostly ASCII pass-through)
        if (!matched) {
            std::string seq1 = text.substr(i, 1);
            if (devanagari_map_.find(seq1) != devanagari_map_.end()) {
                result += devanagari_map_.at(seq1);
            } else if (tamil_map_.find(seq1) != tamil_map_.end()) {
                result += tamil_map_.at(seq1);
            } else {
                result += seq1;  // Pass through unmapped characters
            }
            i += 1;
        }
    }
    
    return result;
}

bool RomanizationMap::hasMapping(const std::string& devanagari) const {
    return devanagari_map_.find(devanagari) != devanagari_map_.end() ||
           tamil_map_.find(devanagari) != tamil_map_.end();
}

std::shared_ptr<RomanizationMap> RomanizationMap::getInstance() {
    static auto instance = std::make_shared<RomanizationMap>();
    return instance;
}

// ═════════════════════════════════════════════════════════════════════════════
// TextFeatureExtractor Implementation
// ═════════════════════════════════════════════════════════════════════════════

TextFeatureExtractor::TextFeatureExtractor()
    : romanization_map_(RomanizationMap::getInstance()) {
    LOG_INFO("TextFeatureExtractor initialized");
}

std::tuple<TFIDFMatrix, NgramFreqMap, KeywordVelocityMap>
TextFeatureExtractor::extractAllFeatures(
    const std::vector<fmcg::ReviewRecord>& reviews,
    const std::vector<std::string>& keywords) {
    
    LOG_INFO("Extracting all text features from " + std::to_string(reviews.size()) + " reviews");
    
    auto tfidf = extractTFIDF(reviews, 5, 10000);
    auto ngrams = extractNgrams(reviews);
    auto velocity = trackKeywordVelocity(reviews, keywords);
    
    LOG_INFO("Feature extraction complete: " + std::to_string(tfidf.numTerms()) + 
             " terms, " + std::to_string(ngrams.bigramCount()) + " bigrams, " +
             std::to_string(ngrams.trigramCount()) + " trigrams");
    
    return std::make_tuple(tfidf, ngrams, velocity);
}

TFIDFMatrix TextFeatureExtractor::extractTFIDF(
    const std::vector<fmcg::ReviewRecord>& reviews,
    int min_doc_freq,
    int max_features) {
    
    LOG_INFO("Extracting TF-IDF matrix from " + std::to_string(reviews.size()) + " reviews");
    
    // Tokenize all documents
    std::vector<std::vector<std::string>> all_tokens;
    for (const auto& review : reviews) {
        auto tokens = tokenize(review.clean_text, review.language);
        all_tokens.push_back(tokens);
    }

    // Compute document frequency
    auto doc_freq = computeDocFreq(all_tokens);

    // Build vocabulary with filtering
    auto vocabulary = buildVocabulary(doc_freq, min_doc_freq, max_features);
    LOG_INFO("Built vocabulary with " + std::to_string(vocabulary.size()) + " terms");

    // Compute IDF for each term
    auto idf = computeIDF(all_tokens, vocabulary);

    // Build TF-IDF matrix
    TFIDFMatrix result;
    result.vocabulary = vocabulary;
    
    // Build term names vector for interpretability
    result.term_names.resize(vocabulary.size());
    for (const auto& [term, idx] : vocabulary) {
        if (idx >= 0 && idx < (int)result.term_names.size()) {
            result.term_names[idx] = term;
        }
    }

    // Compute TF-IDF for each document
    for (const auto& tokens : all_tokens) {
        auto tf = computeTF(tokens);
        
        SparseRow row;
        for (const auto& [term, tf_val] : tf) {
            if (vocabulary.find(term) != vocabulary.end()) {
                int col_idx = vocabulary.at(term);
                double idf_val = idf.at(term);
                double tfidf_val = tf_val * idf_val;
                
                if (tfidf_val > 1e-10) {  // Skip near-zero values
                    row.indices_values[col_idx] = tfidf_val;
                }
            }
        }
        result.rows.push_back(row);
    }

    LOG_INFO("TF-IDF matrix complete: " + std::to_string(result.rows.size()) + 
             " docs x " + std::to_string(result.vocabulary.size()) + " terms");
    
    return result;
}

NgramFreqMap TextFeatureExtractor::extractNgrams(
    const std::vector<fmcg::ReviewRecord>& reviews) {
    
    LOG_INFO("Extracting n-grams from " + std::to_string(reviews.size()) + " reviews");
    
    NgramFreqMap result;
    
    for (const auto& review : reviews) {
        auto tokens = tokenize(review.clean_text, review.language);
        
        // Extract bigrams
        auto bigrams = extractBigrams(tokens);
        for (const auto& bigram : bigrams) {
            result.bigrams[bigram]++;
        }
        
        // Extract trigrams
        auto trigrams = extractTrigrams(tokens);
        for (const auto& trigram : trigrams) {
            result.trigrams[trigram]++;
        }
    }

    LOG_INFO("N-gram extraction complete: " + std::to_string(result.bigrams.size()) +
             " bigrams, " + std::to_string(result.trigrams.size()) + " trigrams");
    
    return result;
}

KeywordVelocityMap TextFeatureExtractor::trackKeywordVelocity(
    const std::vector<fmcg::ReviewRecord>& reviews,
    const std::vector<std::string>& keywords) {
    
    LOG_INFO("Tracking keyword velocity for " + std::to_string(keywords.size()) + " keywords");
    
    KeywordVelocityMap result;
    
    // Initialize maps for each keyword
    std::map<std::string, std::map<std::pair<int, int>, int>> keyword_week_counts;
    for (const auto& keyword : keywords) {
        keyword_week_counts[keyword] = {};
    }
    
    // Count keyword occurrences per week
    for (const auto& review : reviews) {
        auto [year, week] = extractWeek(review.timestamp);
        std::pair<int, int> week_key = {year, week};
        
        for (const auto& keyword : keywords) {
            if (containsKeyword(review.clean_text, keyword)) {
                keyword_week_counts[keyword][week_key]++;
            }
        }
    }
    
    // Convert to velocity format with growth rates
    for (const auto& [keyword, week_counts] : keyword_week_counts) {
        std::vector<KeywordWeekData> velocity_data;
        
        // Sort by (year, week)
        std::vector<std::pair<std::pair<int, int>, int>> sorted_weeks(
            week_counts.begin(), week_counts.end());
        std::sort(sorted_weeks.begin(), sorted_weeks.end());
        
        int prev_count = 0;
        for (const auto& [week_key, count] : sorted_weeks) {
            auto [year, week] = week_key;
            double growth_rate = (prev_count > 0) ? computeGrowthRate(count, prev_count) : 0.0;
            
            velocity_data.push_back({week, year, count, growth_rate});
            prev_count = count;
        }
        
        result[keyword] = velocity_data;
    }
    
    LOG_INFO("Keyword velocity tracking complete");
    return result;
}

// ══════════════════════════════════════════════════════════════════════════════
// Helper Methods
// ══════════════════════════════════════════════════════════════════════════════

std::vector<std::string> TextFeatureExtractor::tokenize(
    const std::string& text,
    fmcg::Language language) const {
    
    std::string processed = text;
    
    // Apply romanization for Hindi/Tamil
    if (language == fmcg::Language::Hindi || language == fmcg::Language::Tamil) {
        processed = romanization_map_->romanize(text);
    }
    
    // Split on whitespace and punctuation
    std::vector<std::string> tokens;
    std::string token;
    
    for (char c : processed) {
        if (std::isspace(c) || std::ispunct(c)) {
            if (!token.empty()) {
                tokens.push_back(token);
                token.clear();
            }
        } else {
            token += c;
        }
    }
    
    if (!token.empty()) {
        tokens.push_back(token);
    }
    
    return tokens;
}

std::unordered_map<std::string, int> TextFeatureExtractor::computeDocFreq(
    const std::vector<std::vector<std::string>>& all_tokens) const {
    
    std::unordered_map<std::string, int> doc_freq;
    
    for (const auto& tokens : all_tokens) {
        std::set<std::string> unique_terms(tokens.begin(), tokens.end());
        for (const auto& term : unique_terms) {
            doc_freq[term]++;
        }
    }
    
    return doc_freq;
}

std::unordered_map<std::string, int> TextFeatureExtractor::buildVocabulary(
    const std::unordered_map<std::string, int>& doc_freq,
    int min_doc_freq,
    int max_features) const {
    
    // Filter terms by minimum document frequency
    std::vector<std::pair<int, std::string>> term_freqs;
    for (const auto& [term, freq] : doc_freq) {
        if (freq >= min_doc_freq) {
            term_freqs.push_back({freq, term});
        }
    }
    
    // Sort by frequency (descending)
    std::sort(term_freqs.rbegin(), term_freqs.rend());
    
    // Keep top max_features
    std::unordered_map<std::string, int> vocabulary;
    for (int i = 0; i < std::min((int)term_freqs.size(), max_features); ++i) {
        vocabulary[term_freqs[i].second] = i;
    }
    
    return vocabulary;
}

std::unordered_map<std::string, double> TextFeatureExtractor::computeTF(
    const std::vector<std::string>& tokens) const {
    
    std::unordered_map<std::string, double> tf;
    int total_tokens = tokens.size();
    
    if (total_tokens == 0) return tf;
    
    std::unordered_map<std::string, int> term_count;
    for (const auto& token : tokens) {
        term_count[token]++;
    }
    
    for (const auto& [term, count] : term_count) {
        tf[term] = static_cast<double>(count) / total_tokens;
    }
    
    return tf;
}

std::unordered_map<std::string, double> TextFeatureExtractor::computeIDF(
    const std::vector<std::vector<std::string>>& all_tokens,
    const std::unordered_map<std::string, int>& vocabulary) const {
    
    std::unordered_map<std::string, double> idf;
    int num_docs = all_tokens.size();
    
    if (num_docs == 0) return idf;
    
    // Compute document frequency for terms in vocabulary
    std::unordered_map<std::string, int> doc_freq;
    for (const auto& tokens : all_tokens) {
        std::set<std::string> unique_terms(tokens.begin(), tokens.end());
        for (const auto& term : unique_terms) {
            if (vocabulary.find(term) != vocabulary.end()) {
                doc_freq[term]++;
            }
        }
    }
    
    // Compute IDF
    for (const auto& [term, idx] : vocabulary) {
        int df = doc_freq[term];
        if (df > 0) {
            // Standard IDF: log(total_docs / doc_freq)
            idf[term] = std::log(static_cast<double>(num_docs) / df);
        } else {
            idf[term] = 0.0;
        }
    }
    
    return idf;
}

std::vector<std::string> TextFeatureExtractor::extractBigrams(
    const std::vector<std::string>& tokens) const {
    
    std::vector<std::string> bigrams;
    
    for (size_t i = 0; i + 1 < tokens.size(); ++i) {
        bigrams.push_back(tokens[i] + " " + tokens[i + 1]);
    }
    
    return bigrams;
}

std::vector<std::string> TextFeatureExtractor::extractTrigrams(
    const std::vector<std::string>& tokens) const {
    
    std::vector<std::string> trigrams;
    
    for (size_t i = 0; i + 2 < tokens.size(); ++i) {
        trigrams.push_back(tokens[i] + " " + tokens[i + 1] + " " + tokens[i + 2]);
    }
    
    return trigrams;
}

std::pair<int, int> TextFeatureExtractor::extractWeek(
    const std::string& timestamp) const {
    
    // Parse ISO-8601 timestamp: YYYY-MM-DD[THH:MM:SS]
    try {
        int year = std::stoi(timestamp.substr(0, 4));
        int month = std::stoi(timestamp.substr(5, 2));
        int day = std::stoi(timestamp.substr(8, 2));
        
        // Compute ISO week number (simplified Gregorian algorithm)
        // This is a simplified approximation; for production use a proper date library
        int totalDays = day;
        
        // Days in each month (non-leap year)
        int daysInMonth[] = {0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334};
        totalDays += daysInMonth[month - 1];
        
        // Leap year adjustment
        if (month > 2 && ((year % 4 == 0 && year % 100 != 0) || (year % 400 == 0))) {
            totalDays++;
        }
        
        // Compute ISO week (Monday-based, week starts on Monday)
        int weekNumber = (totalDays + 5) / 7;  // Simplified; real ISO 8601 is more complex
        
        return {year, std::max(1, weekNumber)};
    } catch (...) {
        LOG_WARN("Failed to parse timestamp: " + timestamp);
        return {2024, 1};  // Default fallback
    }
}

bool TextFeatureExtractor::containsKeyword(const std::string& text,
                                          const std::string& keyword) const {
    
    // Case-insensitive substring search
    std::string lower_text = text;
    std::string lower_keyword = keyword;
    
    std::transform(lower_text.begin(), lower_text.end(), 
                   lower_text.begin(), ::tolower);
    std::transform(lower_keyword.begin(), lower_keyword.end(), 
                   lower_keyword.begin(), ::tolower);
    
    return lower_text.find(lower_keyword) != std::string::npos;
}

double TextFeatureExtractor::computeGrowthRate(int current_count, 
                                              int previous_count) const {
    
    if (previous_count == 0) {
        return (current_count > 0) ? 100.0 : 0.0;  // 100% growth from 0
    }
    
    return ((static_cast<double>(current_count) - previous_count) / previous_count) * 100.0;
}

double TFIDFMatrix::get(size_t doc_idx, const std::string& term) const {
    if (doc_idx >= rows.size() || vocabulary.find(term) == vocabulary.end()) {
        return 0.0;
    }
    
    int col_idx = vocabulary.at(term);
    const auto& row = rows[doc_idx];
    
    if (row.indices_values.find(col_idx) != row.indices_values.end()) {
        return row.indices_values.at(col_idx);
    }
    
    return 0.0;
}

} // namespace Preprocessing
} // namespace ConsumerAI
