#include "fmcg_intel/analytics_engine.h"

#include <cmath>
#include <numeric>
#include <algorithm>

namespace fmcg {

AnalyticsEngine::AnalyticsEngine() = default;

// ── Demand Forecasting (Simple Linear Regression) ────────────────────────────

std::vector<Forecast> AnalyticsEngine::forecast_demand(
    const Eigen::MatrixXd& history,
    int horizon_days
) const {
    // history columns: 0 = units_sold, 1 = revenue, 2 = price
    const int n = static_cast<int>(history.rows());
    if (n < 2) return {};

    // Simple OLS on time index vs. units_sold
    Eigen::VectorXd t = Eigen::VectorXd::LinSpaced(n, 0, n - 1);
    Eigen::VectorXd y = history.col(0);

    double t_mean = t.mean();
    double y_mean = y.mean();

    double num = 0.0, den = 0.0;
    for (int i = 0; i < n; ++i) {
        num += (t(i) - t_mean) * (y(i) - y_mean);
        den += (t(i) - t_mean) * (t(i) - t_mean);
    }

    double slope     = (den != 0.0) ? num / den : 0.0;
    double intercept = y_mean - slope * t_mean;

    // Residual std-dev for confidence bands
    double sse = 0.0;
    for (int i = 0; i < n; ++i) {
        double resid = y(i) - (intercept + slope * t(i));
        sse += resid * resid;
    }
    double residual_std = (n > 2) ? std::sqrt(sse / (n - 2)) : 0.0;

    // Produce forecasts
    std::vector<Forecast> results;
    results.reserve(horizon_days);

    for (int d = 1; d <= horizon_days; ++d) {
        double t_val = n - 1 + d;
        double pred  = intercept + slope * t_val;

        Forecast f;
        f.sku_id          = "aggregate";
        f.date            = "T+" + std::to_string(d);
        f.predicted_units = pred;
        f.confidence_low  = pred - 1.96 * residual_std;
        f.confidence_high = pred + 1.96 * residual_std;
        results.push_back(std::move(f));
    }

    return results;
}

// ── Price Elasticity ─────────────────────────────────────────────────────────

Eigen::VectorXd AnalyticsEngine::compute_elasticity(
    const Eigen::MatrixXd& price_qty_matrix
) const {
    // Columns: 0 = quantity, 1 = price
    const int n = static_cast<int>(price_qty_matrix.rows());
    if (n < 2) return Eigen::VectorXd::Zero(1);

    // Point elasticity between consecutive observations
    Eigen::VectorXd elasticities(n - 1);

    for (int i = 1; i < n; ++i) {
        double dq = price_qty_matrix(i, 0) - price_qty_matrix(i - 1, 0);
        double dp = price_qty_matrix(i, 1) - price_qty_matrix(i - 1, 1);
        double q  = price_qty_matrix(i - 1, 0);
        double p  = price_qty_matrix(i - 1, 1);

        if (dp != 0.0 && q != 0.0) {
            elasticities(i - 1) = (dq / q) / (dp / p);
        } else {
            elasticities(i - 1) = 0.0;
        }
    }

    return elasticities;
}

// ── Anomaly Detection ────────────────────────────────────────────────────────

std::vector<int> AnalyticsEngine::detect_anomalies(
    const Eigen::VectorXd& series,
    double z_threshold
) const {
    const int n = static_cast<int>(series.size());
    if (n < 2) return {};

    double mean = series.mean();
    double sq_sum = 0.0;
    for (int i = 0; i < n; ++i) {
        sq_sum += (series(i) - mean) * (series(i) - mean);
    }
    double stddev = std::sqrt(sq_sum / n);

    std::vector<int> anomaly_indices;
    if (stddev == 0.0) return anomaly_indices;

    for (int i = 0; i < n; ++i) {
        double z = std::abs(series(i) - mean) / stddev;
        if (z > z_threshold) {
            anomaly_indices.push_back(i);
        }
    }

    return anomaly_indices;
}

// ── Serialization ────────────────────────────────────────────────────────────

nlohmann::json AnalyticsEngine::to_json() const {
    return nlohmann::json{
        {"engine", "AnalyticsEngine"},
        {"version", "1.0.0"},
        {"capabilities", {"demand_forecast", "price_elasticity", "anomaly_detection"}}
    };
}

} // namespace fmcg
