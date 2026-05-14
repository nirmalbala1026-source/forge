#pragma once

#include <string>
#include <vector>
#include <Eigen/Dense>
#include <nlohmann/json.hpp>

namespace fmcg {

/**
 * @brief Forecast result for a single SKU.
 */
struct Forecast {
    std::string sku_id;
    std::string date;
    double      predicted_units;
    double      confidence_low;
    double      confidence_high;
};

/**
 * @brief Core analytics engine — demand forecasting, price-elasticity
 *        estimation, and anomaly detection.
 */
class AnalyticsEngine {
public:
    AnalyticsEngine();

    /// Run a simple linear-regression demand forecast on the given matrix.
    std::vector<Forecast> forecast_demand(
        const Eigen::MatrixXd& history,
        int horizon_days
    ) const;

    /// Compute price-elasticity coefficients per SKU.
    Eigen::VectorXd compute_elasticity(
        const Eigen::MatrixXd& price_qty_matrix
    ) const;

    /// Detect anomalous sales spikes / drops (Z-score based).
    std::vector<int> detect_anomalies(
        const Eigen::VectorXd& series,
        double z_threshold = 2.5
    ) const;

    /// Serialize the current engine state to JSON.
    nlohmann::json to_json() const;
};

} // namespace fmcg
