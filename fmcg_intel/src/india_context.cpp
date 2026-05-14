#include "fmcg_intel/india_context.h"

#include <algorithm>
#include <chrono>
#include <cctype>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace fmcg {
namespace {

using Clock = std::chrono::steady_clock;

double elapsed_ms(Clock::time_point start) {
    return std::chrono::duration<double, std::milli>(Clock::now() - start).count();
}

std::string trim(std::string s) {
    auto not_space = [](unsigned char ch) { return !std::isspace(ch); };
    s.erase(s.begin(), std::find_if(s.begin(), s.end(), not_space));
    s.erase(std::find_if(s.rbegin(), s.rend(), not_space).base(), s.end());
    return s;
}

std::vector<std::string> split_csv_line(const std::string& line) {
    std::vector<std::string> fields;
    std::string field;
    bool in_quotes = false;

    for (char ch : line) {
        if (ch == '"') {
            in_quotes = !in_quotes;
            continue;
        }
        if (ch == ',' && !in_quotes) {
            fields.push_back(trim(field));
            field.clear();
            continue;
        }
        field.push_back(ch);
    }

    fields.push_back(trim(field));
    return fields;
}

std::string join_path(const std::string& dir, const std::string& filename) {
    if (dir.empty()) return filename;
    const char last = dir.back();
    if (last == '/' || last == '\\') return dir + filename;
    return dir + "/" + filename;
}

void ensure_json_array(const nlohmann::json& data, const std::string& path) {
    if (!data.is_array()) {
        throw std::runtime_error("IndiaContextLoader: expected JSON array in " + path);
    }
}

} // namespace

const char* climate_zone_to_string(ClimateZone z) {
    switch (z) {
        case ClimateZone::Humid:    return "humid";
        case ClimateZone::Dry:      return "dry";
        case ClimateZone::Coastal:  return "coastal";
        case ClimateZone::Highland: return "highland";
        case ClimateZone::Unknown:  return "unknown";
    }
    return "unknown";
}

ClimateZone climate_zone_from_string(const std::string& s) {
    std::string zone = trim(s);
    std::transform(zone.begin(), zone.end(), zone.begin(), [](unsigned char ch) {
        return static_cast<char>(std::tolower(ch));
    });
    if (zone == "humid") return ClimateZone::Humid;
    if (zone == "dry") return ClimateZone::Dry;
    if (zone == "coastal") return ClimateZone::Coastal;
    if (zone == "highland") return ClimateZone::Highland;
    return ClimateZone::Unknown;
}

void IndiaContextLoader::load_pincode_tiers(const std::string& csv_path) {
    const auto start = Clock::now();
    std::ifstream file(csv_path);
    if (!file.is_open()) {
        throw std::runtime_error("IndiaContextLoader: cannot open " + csv_path);
    }

    std::unordered_map<std::string, PincodeInfo> loaded;
    loaded.reserve(160000);

    std::string line;
    std::getline(file, line);

    while (std::getline(file, line)) {
        if (line.empty()) continue;

        auto fields = split_csv_line(line);
        if (fields.size() < 5) {
            throw std::runtime_error("IndiaContextLoader: invalid PIN-code row in " + csv_path);
        }

        PincodeInfo info{
            fields[0],
            fields[1],
            fields[2],
            fields[3],
            fields[4],
        };
        loaded.emplace(info.pincode, std::move(info));
    }

    stats_.pincode_load_ms = elapsed_ms(start);
    stats_.pincode_count = loaded.size();
    pincodes_ = std::move(loaded);
}

void IndiaContextLoader::load_festival_calendar(const std::string& json_path) {
    const auto start = Clock::now();
    std::ifstream file(json_path);
    if (!file.is_open()) {
        throw std::runtime_error("IndiaContextLoader: cannot open " + json_path);
    }

    nlohmann::json data = nlohmann::json::parse(file);
    ensure_json_array(data, json_path);

    std::vector<FestivalEntry> loaded;
    loaded.reserve(data.size());

    for (const auto& item : data) {
        FestivalEntry entry;
        entry.name = item.at("name").get<std::string>();
        entry.date = item.at("date").get<std::string>();
        entry.region_codes = item.at("region_codes").get<std::vector<std::string>>();
        entry.impact_score = item.at("impact_score").get<double>();
        if (entry.impact_score < 0.0 || entry.impact_score > 1.0) {
            throw std::runtime_error("IndiaContextLoader: festival impact_score out of range in " + json_path);
        }
        loaded.push_back(std::move(entry));
    }

    std::sort(loaded.begin(), loaded.end(), [](const auto& a, const auto& b) {
        return a.date < b.date;
    });

    stats_.festival_load_ms = elapsed_ms(start);
    stats_.festival_count = loaded.size();
    festivals_ = std::move(loaded);
}

void IndiaContextLoader::load_climate_zones(const std::string& csv_path) {
    const auto start = Clock::now();
    std::ifstream file(csv_path);
    if (!file.is_open()) {
        throw std::runtime_error("IndiaContextLoader: cannot open " + csv_path);
    }

    std::unordered_map<std::string, ClimateZone> loaded;
    loaded.reserve(64);

    std::string line;
    std::getline(file, line);

    while (std::getline(file, line)) {
        if (line.empty()) continue;

        auto fields = split_csv_line(line);
        if (fields.size() < 2) {
            throw std::runtime_error("IndiaContextLoader: invalid climate row in " + csv_path);
        }

        loaded.emplace(normalize_key(fields[0]), climate_zone_from_string(fields[1]));
    }

    stats_.climate_load_ms = elapsed_ms(start);
    stats_.climate_count = loaded.size();
    climate_zones_ = std::move(loaded);
}

void IndiaContextLoader::load_language_regions(const std::string& json_path) {
    const auto start = Clock::now();
    std::ifstream file(json_path);
    if (!file.is_open()) {
        throw std::runtime_error("IndiaContextLoader: cannot open " + json_path);
    }

    nlohmann::json data = nlohmann::json::parse(file);
    ensure_json_array(data, json_path);

    std::unordered_map<std::string, LanguageRegion> loaded;
    loaded.reserve(data.size() * 2);

    for (const auto& item : data) {
        LanguageRegion region;
        region.state = item.at("state").get<std::string>();
        region.primary_language = item.at("primary_language").get<std::string>();
        region.secondary_languages = item.at("secondary_languages").get<std::vector<std::string>>();
        loaded.emplace(normalize_key(region.state), std::move(region));
    }

    stats_.language_load_ms = elapsed_ms(start);
    stats_.language_count = loaded.size();
    language_regions_ = std::move(loaded);
}

void IndiaContextLoader::load_all(const std::string& data_dir) {
    const auto all_start = Clock::now();

    load_pincode_tiers(join_path(data_dir, "pincode_tiers.csv"));
    load_festival_calendar(join_path(data_dir, "festival_calendar.json"));
    load_climate_zones(join_path(data_dir, "climate_zones.csv"));
    load_language_regions(join_path(data_dir, "language_regions.json"));

    const double total_ms = elapsed_ms(all_start);
    if (total_ms > 2000.0) {
        throw std::runtime_error("IndiaContextLoader: context maps loaded in more than 2 seconds");
    }
}

const PincodeInfo* IndiaContextLoader::getTier(const std::string& pincode) const {
    const auto it = pincodes_.find(pincode);
    return it == pincodes_.end() ? nullptr : &it->second;
}

std::vector<const FestivalEntry*> IndiaContextLoader::getFestivalsInWindow(
    const std::string& start_date,
    const std::string& end_date) const {

    std::vector<const FestivalEntry*> result;
    auto first = std::lower_bound(
        festivals_.begin(),
        festivals_.end(),
        start_date,
        [](const FestivalEntry& entry, const std::string& date) {
            return entry.date < date;
        });

    for (auto it = first; it != festivals_.end() && it->date <= end_date; ++it) {
        result.push_back(&*it);
    }

    return result;
}

std::vector<const FestivalEntry*> IndiaContextLoader::getFestivalsForRegion(
    const std::string& region_code,
    const std::string& start_date,
    const std::string& end_date) const {

    std::vector<const FestivalEntry*> result;
    for (const auto* festival : getFestivalsInWindow(start_date, end_date)) {
        const auto& codes = festival->region_codes;
        if (std::find(codes.begin(), codes.end(), "ALL") != codes.end() ||
            std::find(codes.begin(), codes.end(), region_code) != codes.end()) {
            result.push_back(festival);
        }
    }
    return result;
}

ClimateZone IndiaContextLoader::getClimateZone(const std::string& state) const {
    const auto it = climate_zones_.find(normalize_key(state));
    return it == climate_zones_.end() ? ClimateZone::Unknown : it->second;
}

const LanguageRegion* IndiaContextLoader::getLanguageRegion(const std::string& state) const {
    const auto it = language_regions_.find(normalize_key(state));
    return it == language_regions_.end() ? nullptr : &it->second;
}

std::string IndiaContextLoader::normalize_key(const std::string& key) {
    std::string normalized = trim(key);
    std::transform(normalized.begin(), normalized.end(), normalized.begin(), [](unsigned char ch) {
        return static_cast<char>(std::tolower(ch));
    });
    return normalized;
}

} // namespace fmcg
