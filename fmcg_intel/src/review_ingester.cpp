#include "fmcg_intel/review_ingester.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <codecvt>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <locale>
#include <sstream>

// ICU headers for Unicode normalization
#include <unicode/unistr.h>
#include <unicode/normlzr.h>
#include <unicode/uchar.h>
#include <unicode/utf8.h>

namespace fs = std::filesystem;

namespace fmcg {

// ═════════════════════════════════════════════════════════════════════════════
// Enum string conversions
// ═════════════════════════════════════════════════════════════════════════════

const char* language_to_string(Language lang) {
    switch (lang) {
        case Language::English:  return "english";
        case Language::Hindi:    return "hindi";
        case Language::Tamil:    return "tamil";
        case Language::Telugu:   return "telugu";
        case Language::Bengali:  return "bengali";
        case Language::Unknown:  return "unknown";
    }
    return "unknown";
}

Language language_from_string(const std::string& s) {
    // Case-insensitive comparison
    std::string lower = s;
    std::transform(lower.begin(), lower.end(), lower.begin(),
                   [](unsigned char c){ return std::tolower(c); });
    if (lower == "english" || lower == "en") return Language::English;
    if (lower == "hindi"   || lower == "hi") return Language::Hindi;
    if (lower == "tamil"   || lower == "ta") return Language::Tamil;
    if (lower == "telugu"  || lower == "te") return Language::Telugu;
    if (lower == "bengali" || lower == "bn") return Language::Bengali;
    return Language::Unknown;
}

const char* review_source_to_string(ReviewSource src) {
    switch (src) {
        case ReviewSource::Amazon:    return "amazon";
        case ReviewSource::Flipkart:  return "flipkart";
        case ReviewSource::BigBasket: return "bigbasket";
        case ReviewSource::Unknown:   return "unknown";
    }
    return "unknown";
}

ReviewSource review_source_from_string(const std::string& s) {
    std::string lower = s;
    std::transform(lower.begin(), lower.end(), lower.begin(),
                   [](unsigned char c){ return std::tolower(c); });
    if (lower == "amazon")    return ReviewSource::Amazon;
    if (lower == "flipkart")  return ReviewSource::Flipkart;
    if (lower == "bigbasket") return ReviewSource::BigBasket;
    return ReviewSource::Unknown;
}

// ═════════════════════════════════════════════════════════════════════════════
// Unicode text processing (ICU-based)
// ═════════════════════════════════════════════════════════════════════════════

std::string ReviewIngester::normalize_unicode(const std::string& text) {
    if (text.empty()) return text;

    // Convert UTF-8 → ICU UnicodeString
    icu::UnicodeString ustr = icu::UnicodeString::fromUTF8(text);

    // NFC normalization
    UErrorCode status = U_ZERO_ERROR;
    icu::UnicodeString normalized;
    icu::Normalizer::normalize(ustr, UNORM_NFC, 0, normalized, status);

    if (U_FAILURE(status)) {
        // If normalization fails, return original
        return text;
    }

    // Convert back to UTF-8
    std::string result;
    normalized.toUTF8String(result);
    return result;
}

std::string ReviewIngester::clean_text(const std::string& text) {
    if (text.empty()) return text;

    // Work with ICU UnicodeString for proper Unicode handling
    icu::UnicodeString ustr = icu::UnicodeString::fromUTF8(text);

    // Lowercase
    ustr.toLower();

    // Remove punctuation — keep letters, digits, and whitespace
    icu::UnicodeString cleaned;
    for (int32_t i = 0; i < ustr.length(); ++i) {
        UChar32 ch = ustr.char32At(i);
        if (u_isalpha(ch) || u_isdigit(ch) || u_isWhitespace(ch)) {
            cleaned.append(ch);
        } else {
            // Replace punctuation with space to avoid word merging
            cleaned.append(static_cast<UChar32>(' '));
        }
        // Skip trail surrogates
        if (U_IS_SUPPLEMENTARY(ch)) ++i;
    }

    // Collapse multiple spaces into one
    std::string result;
    cleaned.toUTF8String(result);

    // Simple multi-space collapse
    std::string collapsed;
    collapsed.reserve(result.size());
    bool prev_space = false;
    for (char c : result) {
        if (c == ' ') {
            if (!prev_space) collapsed += c;
            prev_space = true;
        } else {
            collapsed += c;
            prev_space = false;
        }
    }

    // Trim leading/trailing spaces
    auto start = collapsed.find_first_not_of(' ');
    auto end   = collapsed.find_last_not_of(' ');
    if (start == std::string::npos) return "";
    return collapsed.substr(start, end - start + 1);
}

// ═════════════════════════════════════════════════════════════════════════════
// Trigram Language Detector
// ═════════════════════════════════════════════════════════════════════════════

TrigramDetector::TrigramDetector() {
    build_profiles();
}

// ── Script-based detection (fast path for Indic languages) ──────────────────

Language TrigramDetector::detect_by_script(const std::string& text) const {
    // Count characters in each Indic script range
    int devanagari = 0;  // Hindi:   U+0900 – U+097F
    int bengali    = 0;  // Bengali: U+0980 – U+09FF
    int tamil      = 0;  // Tamil:   U+0B80 – U+0BFF
    int telugu     = 0;  // Telugu:  U+0C00 – U+0C7F
    int latin      = 0;  // English: ASCII letters
    int total      = 0;

    const auto* p   = reinterpret_cast<const uint8_t*>(text.data());
    const auto* end = p + text.size();

    while (p < end) {
        UChar32 cp;
        int32_t i = 0;
        int32_t len = static_cast<int32_t>(end - p);
        U8_NEXT(p, i, len, cp);
        if (cp < 0) { p += 1; continue; } // invalid byte
        p += i;

        if (cp < 0x80) {
            if ((cp >= 'A' && cp <= 'Z') || (cp >= 'a' && cp <= 'z')) {
                ++latin;
            }
        } else if (cp >= 0x0900 && cp <= 0x097F) {
            ++devanagari;
        } else if (cp >= 0x0980 && cp <= 0x09FF) {
            ++bengali;
        } else if (cp >= 0x0B80 && cp <= 0x0BFF) {
            ++tamil;
        } else if (cp >= 0x0C00 && cp <= 0x0C7F) {
            ++telugu;
        }
        ++total;
    }

    if (total == 0) return Language::Unknown;

    // Find the dominant script
    int max_count = std::max({devanagari, bengali, tamil, telugu, latin});
    if (max_count == 0) return Language::Unknown;

    // Require at least 30% of characters to be in the detected script
    double threshold = 0.30;
    double ratio = static_cast<double>(max_count) / total;
    if (ratio < threshold) return Language::Unknown;

    if (max_count == devanagari) return Language::Hindi;
    if (max_count == bengali)    return Language::Bengali;
    if (max_count == tamil)      return Language::Tamil;
    if (max_count == telugu)     return Language::Telugu;
    if (max_count == latin)      return Language::English;

    return Language::Unknown;
}

// ── Trigram extraction ──────────────────────────────────────────────────────

std::unordered_map<std::string, int>
TrigramDetector::extract_trigrams(const std::string& text) {
    std::unordered_map<std::string, int> trigrams;
    if (text.size() < 3) return trigrams;

    // Work on lowercased ASCII for trigram extraction
    std::string lower;
    lower.reserve(text.size());
    for (unsigned char c : text) {
        if (c < 0x80) {
            lower += static_cast<char>(std::tolower(c));
        } else {
            lower += c;
        }
    }

    for (std::size_t i = 0; i + 3 <= lower.size(); ++i) {
        std::string tri = lower.substr(i, 3);
        ++trigrams[tri];
    }
    return trigrams;
}

// ── Build seed profiles ─────────────────────────────────────────────────────

void TrigramDetector::build_profiles() {
    // English: common trigrams from a representative English corpus
    profiles_[Language::English] = {
        {" th", 1.0}, {"the", 0.95}, {"he ", 0.90}, {"ing", 0.85},
        {"and", 0.80}, {" an", 0.78}, {"nd ", 0.75}, {"ion", 0.72},
        {"tio", 0.70}, {"ent", 0.68}, {" of", 0.65}, {"of ", 0.63},
        {"ati", 0.60}, {"for", 0.58}, {" in", 0.56}, {"her", 0.54},
        {"ter", 0.52}, {"hat", 0.50}, {"tha", 0.48}, {"ere", 0.46},
        {"ate", 0.44}, {"his", 0.42}, {" is", 0.40}, {"ver", 0.38},
        {"all", 0.36}, {"ith", 0.34}, {"wit", 0.32}, {" wi", 0.30},
        {"thi", 0.28}, {"rea", 0.26}, {"ect", 0.24}, {"pro", 0.22},
        {"ive", 0.20}, {"ess", 0.18}, {" pr", 0.16}, {"est", 0.14},
        {"ous", 0.12}, {"not", 0.10}, {" go", 0.09}, {"goo", 0.08},
        {"ood", 0.07}, {"od ", 0.06}, {"nic", 0.05}, {"ice", 0.04},
        {"bad", 0.03}, {"wor", 0.02}, {"ork", 0.01},
    };

    // Hindi (Devanagari trigrams — UTF-8 encoded)
    profiles_[Language::Hindi] = {
        {"\xe0\xa4\x95\xe0\xa4\xbe\xe0\xa4\xb0", 1.0},   // कार
        {"\xe0\xa4\xae\xe0\xa5\x87\xe0\xa4\x82", 0.9},    // में
        {"\xe0\xa4\x95\xe0\xa5\x87\xe0\xa4\xb2", 0.8},    // केल
        {"\xe0\xa4\xb9\xe0\xa5\x88\xe0\xa4\x82", 0.7},    // हैं
        {"\xe0\xa4\x95\xe0\xa4\xbf\xe0\xa4\xaf", 0.6},    // किय
        {"\xe0\xa4\xaf\xe0\xa4\xbe\xe0\xa4\xa8", 0.5},    // यान
    };

    // Tamil
    profiles_[Language::Tamil] = {
        {"\xe0\xae\x95\xe0\xaf\x81\xe0\xae\xb0", 1.0},   // குர
        {"\xe0\xae\xaa\xe0\xaf\x8b\xe0\xae\xb0", 0.9},    // போர
        {"\xe0\xae\xa4\xe0\xae\xbf\xe0\xae\xb0", 0.8},    // திர
        {"\xe0\xae\xae\xe0\xaf\x81\xe0\xae\x95", 0.7},    // முக
        {"\xe0\xae\xb5\xe0\xae\xbf\xe0\xae\xb0", 0.6},    // விர
    };

    // Telugu
    profiles_[Language::Telugu] = {
        {"\xe0\xb0\x95\xe0\xb0\xbe\xe0\xb0\xb0", 1.0},   // కార
        {"\xe0\xb0\xae\xe0\xb1\x87\xe0\xb0\x82", 0.9},    // మేం
        {"\xe0\xb0\xaa\xe0\xb1\x8d\xe0\xb0\xb0", 0.8},    // ప్ర
        {"\xe0\xb0\xa4\xe0\xb0\xbf\xe0\xb0\xa8", 0.7},    // తిన
        {"\xe0\xb0\xb5\xe0\xb0\xbf\xe0\xb0\xb7", 0.6},    // విష
    };

    // Bengali
    profiles_[Language::Bengali] = {
        {"\xe0\xa6\x95\xe0\xa6\xbe\xe0\xa6\xb0", 1.0},   // কার
        {"\xe0\xa6\xae\xe0\xa7\x87\xe0\xa6\x82", 0.9},    // মেং
        {"\xe0\xa6\xaa\xe0\xa7\x8d\xe0\xa6\xb0", 0.8},    // প্র
        {"\xe0\xa6\xa4\xe0\xa6\xbf\xe0\xa6\xa8", 0.7},    // তিন
        {"\xe0\xa6\xb6\xe0\xa7\x87\xe0\xa6\xb7", 0.6},    // শেষ
    };
}

// ── Scoring ─────────────────────────────────────────────────────────────────

double TrigramDetector::score_against(
    const std::unordered_map<std::string, int>& text_trigrams,
    Language lang) const
{
    auto it = profiles_.find(lang);
    if (it == profiles_.end()) return 0.0;

    const auto& profile = it->second;
    double score = 0.0;
    double total = 0.0;

    for (const auto& [tri, count] : text_trigrams) {
        total += count;
        auto pit = profile.find(tri);
        if (pit != profile.end()) {
            score += count * pit->second;
        }
    }

    return (total > 0.0) ? score / total : 0.0;
}

// ── Main detect() ───────────────────────────────────────────────────────────

Language TrigramDetector::detect(const std::string& text) const {
    if (text.empty()) return Language::Unknown;

    // Stage 1: Script-based detection (unambiguous for Indic scripts)
    Language script_lang = detect_by_script(text);
    if (script_lang != Language::Unknown && script_lang != Language::English) {
        return script_lang;
    }

    // Stage 2: Trigram model for English and mixed/ambiguous text
    auto trigrams = extract_trigrams(text);
    if (trigrams.empty()) return Language::Unknown;

    Language best = Language::Unknown;
    double best_score = -1.0;

    for (auto lang : {Language::English, Language::Hindi, Language::Tamil,
                      Language::Telugu, Language::Bengali}) {
        double s = score_against(trigrams, lang);
        if (s > best_score) {
            best_score = s;
            best = lang;
        }
    }

    // Require a minimum confidence threshold
    if (best_score < 0.01) return Language::Unknown;
    return best;
}

// ═════════════════════════════════════════════════════════════════════════════
// ReviewIngester
// ═════════════════════════════════════════════════════════════════════════════

ReviewIngester::ReviewIngester() = default;

ReviewSource ReviewIngester::parse_source(const std::string& src) {
    return review_source_from_string(src);
}

bool ReviewIngester::validate_record(const nlohmann::json& j, std::string& err) {
    if (!j.is_object()) {
        err = "record is not a JSON object";
        return false;
    }

    static const std::vector<std::string> required = {
        "review_id", "product_id", "rating", "text", "source", "timestamp"
    };

    for (const auto& field : required) {
        if (!j.contains(field)) {
            err = "missing required field: " + field;
            return false;
        }
    }

    // rating must be numeric
    if (!j["rating"].is_number()) {
        err = "rating is not a number";
        return false;
    }

    double rating = j["rating"].get<double>();
    if (rating < 0.0 || rating > 5.0) {
        err = "rating out of range [0, 5]: " + std::to_string(rating);
        return false;
    }

    // text must be a non-empty string
    if (!j["text"].is_string() || j["text"].get<std::string>().empty()) {
        err = "text is empty or not a string";
        return false;
    }

    // source must be valid
    auto src = review_source_from_string(j["source"].get<std::string>());
    if (src == ReviewSource::Unknown) {
        err = "unknown source: " + j["source"].get<std::string>();
        return false;
    }

    return true;
}

bool ReviewIngester::parse_record(const nlohmann::json& j, ReviewRecord& out,
                                   std::string& err) const {
    if (!validate_record(j, err)) return false;

    out.review_id  = j["review_id"].get<std::string>();
    out.product_id = j["product_id"].get<std::string>();
    out.rating     = j["rating"].get<double>();
    out.timestamp  = j["timestamp"].get<std::string>();
    out.source     = parse_source(j["source"].get<std::string>());

    // Text processing pipeline
    std::string raw_text = j["text"].get<std::string>();
    out.text       = normalize_unicode(raw_text);
    out.clean_text = clean_text(out.text);

    // Language detection: use provided field if present, else auto-detect
    if (j.contains("language") && j["language"].is_string()) {
        out.language = language_from_string(j["language"].get<std::string>());
        // If the provided language is unknown, try auto-detection
        if (out.language == Language::Unknown) {
            out.language = detector_.detect(out.text);
        }
    } else {
        out.language = detector_.detect(out.text);
    }

    return true;
}

// ── Batch ingestion ─────────────────────────────────────────────────────────

ReviewIngestResult ReviewIngester::ingest(const std::string& reviews_dir,
                                          const std::string& error_log_path) const {
    ReviewIngestResult result;

    if (!fs::is_directory(reviews_dir)) {
        result.warnings.push_back("Not a directory: " + reviews_dir);
        return result;
    }

    // Collect all *.json files
    std::vector<fs::path> json_files;
    for (const auto& entry : fs::directory_iterator(reviews_dir)) {
        if (entry.is_regular_file() && entry.path().extension() == ".json") {
            json_files.push_back(entry.path());
        }
    }

    std::sort(json_files.begin(), json_files.end());

    // Process each file
    for (const auto& file_path : json_files) {
        ++result.files_processed;

        std::ifstream file(file_path);
        if (!file.is_open()) {
            result.warnings.push_back("Cannot open file: " + file_path.string());
            continue;
        }

        nlohmann::json parsed;
        try {
            parsed = nlohmann::json::parse(file);
        } catch (const nlohmann::json::parse_error& e) {
            result.warnings.push_back(
                "JSON parse error in " + file_path.string() + ": " + e.what()
            );
            continue;
        }

        // Handle both a single object and an array of objects
        std::vector<nlohmann::json> items;
        if (parsed.is_array()) {
            for (auto& elem : parsed) {
                items.push_back(std::move(elem));
            }
        } else if (parsed.is_object()) {
            // Could be {"reviews": [...]} wrapper or a single record
            if (parsed.contains("reviews") && parsed["reviews"].is_array()) {
                for (auto& elem : parsed["reviews"]) {
                    items.push_back(std::move(elem));
                }
            } else {
                items.push_back(std::move(parsed));
            }
        }

        for (std::size_t idx = 0; idx < items.size(); ++idx) {
            ++result.records_parsed;

            ReviewRecord rec;
            std::string err;

            if (parse_record(items[idx], rec, err)) {
                // Log unknown language but still keep the record
                if (rec.language == Language::Unknown) {
                    std::string rid = rec.review_id;
                    result.warnings.push_back(
                        file_path.filename().string() + " record " +
                        std::to_string(idx) + " (review_id=" + rid +
                        "): unknown language detected"
                    );
                }
                result.records.push_back(std::move(rec));
            } else {
                ++result.records_skipped;
                result.warnings.push_back(
                    file_path.filename().string() + " record " +
                    std::to_string(idx) + ": skipped — " + err
                );
            }
        }
    }

    // Write error log
    if (!error_log_path.empty() && !result.warnings.empty()) {
        std::ofstream log(error_log_path, std::ios::trunc);
        if (log.is_open()) {
            log << "# Review Ingestion Log\n"
                << "# Directory: " << reviews_dir << "\n"
                << "# Files processed: " << result.files_processed << "\n"
                << "# Records parsed: " << result.records_parsed << "\n"
                << "# Records accepted: " << result.records.size() << "\n"
                << "# Records skipped: " << result.records_skipped << "\n"
                << "# Warnings: " << result.warnings.size() << "\n\n";

            for (const auto& w : result.warnings) {
                log << "  " << w << "\n";
            }
        }
    }

    std::cout << "[ReviewIngester] " << reviews_dir << "\n"
              << "  " << result.files_processed << " files  |  "
              << result.records.size() << " accepted  |  "
              << result.records_skipped << " skipped  |  "
              << result.warnings.size() << " warnings\n";

    return result;
}

} // namespace fmcg
