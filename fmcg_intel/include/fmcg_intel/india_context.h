#pragma once

/**
 * @file  india_context.h
 * @brief Loads and caches India-specific geographic/cultural context data:
 *        PIN-code tiers, festival calendar, climate zones, language regions.
 *
 * All lookups are O(1) via std::unordered_map.  The full dataset (100K+
 * PIN codes, ~150 festivals, 36 states) loads in < 2 seconds.
 */

#include <string>
#include <vector>
#include <unordered_map>
#include <cstdint>
#include <nlohmann/json.hpp>

namespace fmcg {

// ═════════════════════════════════════════════════════════════════════════════
// Data Structures
// ═════════════════════════════════════════════════════════════════════════════

/**
 * @brief PIN-code metadata from the tier mapping CSV.
 */
struct PincodeInfo {
    std::string pincode;
    std::string state;
    std::string tier;          // "1", "2", "3"
    std::string urban_rural;   // "urban" or "rural"
    std::string district;
};

/**
 * @brief A festival / holiday entry from the calendar JSON.
 */
struct FestivalEntry {
    std::string              name;
    std::string              date;           // YYYY-MM-DD
    std::vector<std::string> region_codes;
    double                   impact_score;   // 0.0 – 1.0
};

/**
 * @brief Climate classification.
 */
enum class ClimateZone : uint8_t {
    Humid,
    Dry,
    Coastal,
    Highland,
    Unknown,
};

const char*  climate_zone_to_string(ClimateZone z);
ClimateZone  climate_zone_from_string(const std::string& s);

/**
 * @brief Language profile for a state/region.
 */
struct LanguageRegion {
    std::string              state;
    std::string              primary_language;
    std::vector<std::string> secondary_languages;
};

/**
 * @brief Timing statistics for each data source load.
 */
struct ContextLoadStats {
    double      pincode_load_ms  = 0.0;
    double      festival_load_ms = 0.0;
    double      climate_load_ms  = 0.0;
    double      language_load_ms = 0.0;
    std::size_t pincode_count    = 0;
    std::size_t festival_count   = 0;
    std::size_t climate_count    = 0;
    std::size_t language_count   = 0;
};

// ═════════════════════════════════════════════════════════════════════════════
// IndiaContextLoader
// ═════════════════════════════════════════════════════════════════════════════

/**
 * @brief Loads and caches India-specific contextual data for the analytics
 *        engine.  All maps use unordered_map for O(1) lookups.
 */
class IndiaContextLoader {
public:
    IndiaContextLoader() = default;

    // ── Individual loaders ───────────────────────────────────────────────────

    /// Load PIN-code → tier mapping from CSV.
    /// Columns: pincode, state, tier, urban_rural, district
    void load_pincode_tiers(const std::string& csv_path);

    /// Load festival calendar from JSON.
    /// Array of: {name, date, region_codes[], impact_score}
    void load_festival_calendar(const std::string& json_path);

    /// Load climate zone mapping from CSV.
    /// Columns: state, zone
    void load_climate_zones(const std::string& csv_path);

    /// Load language-region mapping from JSON.
    /// Array of: {state, primary_language, secondary_languages[]}
    void load_language_regions(const std::string& json_path);

    /// Convenience: load all four from a data directory using default filenames.
    ///   pincode_tiers.csv, festival_calendar.json,
    ///   climate_zones.csv, language_regions.json
    void load_all(const std::string& data_dir);

    // ── Query API ────────────────────────────────────────────────────────────

    /// O(1) lookup — returns nullptr if the PIN code is not found.
    const PincodeInfo* getTier(const std::string& pincode) const;

    /// Returns all festivals whose date falls within [start_date, end_date]
    /// (inclusive, string comparison on YYYY-MM-DD).
    std::vector<const FestivalEntry*> getFestivalsInWindow(
        const std::string& start_date,
        const std::string& end_date) const;

    /// Returns festivals matching a specific region code within a date window.
    std::vector<const FestivalEntry*> getFestivalsForRegion(
        const std::string& region_code,
        const std::string& start_date,
        const std::string& end_date) const;

    /// O(1) lookup — returns ClimateZone::Unknown if the state is not found.
    ClimateZone getClimateZone(const std::string& state) const;

    /// O(1) lookup — returns nullptr if the state is not found.
    const LanguageRegion* getLanguageRegion(const std::string& state) const;

    /// Load performance statistics.
    const ContextLoadStats& stats() const { return stats_; }

    // ── Counts ───────────────────────────────────────────────────────────────

    std::size_t pincode_count()  const { return pincodes_.size(); }
    std::size_t festival_count() const { return festivals_.size(); }
    std::size_t climate_count()  const { return climate_zones_.size(); }
    std::size_t language_count() const { return language_regions_.size(); }

private:
    std::unordered_map<std::string, PincodeInfo>    pincodes_;
    std::vector<FestivalEntry>                       festivals_;  // sorted by date
    std::unordered_map<std::string, ClimateZone>    climate_zones_;
    std::unordered_map<std::string, LanguageRegion> language_regions_;
    ContextLoadStats                                 stats_;

    /// Normalize a state name for consistent map keys (lowercase, trimmed).
    static std::string normalize_key(const std::string& key);
};

} // namespace fmcg
