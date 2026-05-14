#pragma once

#include <string>
#include <vector>
#include <unordered_map>
#include <nlohmann/json.hpp>
#include <Eigen/Dense>

namespace fmcg {

/**
 * @brief Represents a single SKU sales record ingested from CSV / JSON.
 */
struct SalesRecord {
    std::string sku_id;
    std::string date;          // ISO-8601
    double      units_sold;
    double      revenue;
    double      price;
    std::string region;
    std::string channel;       // e.g. "online", "retail"
};

/**
 * @brief Loads and parses raw data files from the /data directory.
 */
class DataLoader {
public:
    explicit DataLoader(const std::string& data_dir);

    /// Load a CSV file and return a vector of SalesRecords.
    std::vector<SalesRecord> load_csv(const std::string& filename) const;

    /// Load a JSON file and return the parsed nlohmann::json object.
    nlohmann::json load_json(const std::string& filename) const;

    /// Convert a vector of SalesRecords into an Eigen matrix
    /// (rows = records, cols = numeric fields).
    Eigen::MatrixXd to_matrix(const std::vector<SalesRecord>& records) const;

private:
    std::string data_dir_;
};

} // namespace fmcg
