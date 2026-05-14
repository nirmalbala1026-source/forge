#include "fmcg_intel/data_loader.h"

#include <fstream>
#include <sstream>
#include <stdexcept>
#include <filesystem>

namespace fmcg {

DataLoader::DataLoader(const std::string& data_dir)
    : data_dir_(data_dir)
{
    if (!std::filesystem::is_directory(data_dir_)) {
        throw std::runtime_error("DataLoader: directory does not exist — " + data_dir_);
    }
}

// ── CSV Loading ──────────────────────────────────────────────────────────────

std::vector<SalesRecord> DataLoader::load_csv(const std::string& filename) const {
    const auto path = data_dir_ + "/" + filename;
    std::ifstream file(path);
    if (!file.is_open()) {
        throw std::runtime_error("DataLoader::load_csv: cannot open " + path);
    }

    std::vector<SalesRecord> records;
    std::string line;

    // Skip header row
    std::getline(file, line);

    while (std::getline(file, line)) {
        if (line.empty()) continue;

        std::istringstream ss(line);
        SalesRecord rec;
        std::string token;

        std::getline(ss, rec.sku_id,  ',');
        std::getline(ss, rec.date,    ',');

        std::getline(ss, token, ',');
        rec.units_sold = std::stod(token);

        std::getline(ss, token, ',');
        rec.revenue = std::stod(token);

        std::getline(ss, token, ',');
        rec.price = std::stod(token);

        std::getline(ss, rec.region,  ',');
        std::getline(ss, rec.channel, ',');

        records.push_back(std::move(rec));
    }

    return records;
}

// ── JSON Loading ─────────────────────────────────────────────────────────────

nlohmann::json DataLoader::load_json(const std::string& filename) const {
    const auto path = data_dir_ + "/" + filename;
    std::ifstream file(path);
    if (!file.is_open()) {
        throw std::runtime_error("DataLoader::load_json: cannot open " + path);
    }
    return nlohmann::json::parse(file);
}

// ── Matrix Conversion ────────────────────────────────────────────────────────

Eigen::MatrixXd DataLoader::to_matrix(const std::vector<SalesRecord>& records) const {
    // Columns: units_sold, revenue, price
    const int cols = 3;
    Eigen::MatrixXd mat(static_cast<int>(records.size()), cols);

    for (int i = 0; i < static_cast<int>(records.size()); ++i) {
        mat(i, 0) = records[i].units_sold;
        mat(i, 1) = records[i].revenue;
        mat(i, 2) = records[i].price;
    }

    return mat;
}

} // namespace fmcg
