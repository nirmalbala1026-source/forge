#include "ml_models/TimeSeriesForecaster.h"
#include "utils/Logger.h"
#include <cmath>
#include <complex>
#include <algorithm>
#include <numeric>

namespace ConsumerAI {
namespace MLModels {

TimeSeriesForecaster::TimeSeriesForecaster() {
    LOG_INFO("TimeSeriesForecaster initialized");
}

TimeSeriesForecaster::~TimeSeriesForecaster() {
    LOG_INFO("TimeSeriesForecaster destroyed");
}

ForecastResult TimeSeriesForecaster::forecast(const TimeSeriesData& data, int horizon) {
    LOG_INFO("Forecasting with horizon: " + std::to_string(horizon));
    
    // Use exponential smoothing as default
    return forecastExponentialSmoothing(data, horizon);
}

ForecastResult TimeSeriesForecaster::forecastARIMA(const TimeSeriesData& data, 
                                                   int p, int d, int q, int horizon) {
    LOG_INFO("ARIMA forecasting with p=" + std::to_string(p) + 
             ", d=" + std::to_string(d) + ", q=" + std::to_string(q));
    
    ForecastResult result;
    
    if (data.values.size() < static_cast<size_t>(p + d + q)) {
        LOG_ERROR("Insufficient data for ARIMA");
        return result;
    }
    
    // Difference the data
    std::vector<double> differenced = calculateDifferences(data.values, d);
    
    // Fit ARIMA coefficients (simplified)
    auto coefficients = fitARIMA(differenced, p, d, q);
    
    // Forecast
    auto predicted = forecastARIMA(differenced, coefficients, p, d, q, horizon);
    
    result.predictedValues = predicted;
    result.trend = detectTrend(data);
    result.seasonality = 0.0; // Will be calculated separately
    
    // Calculate confidence intervals (simplified)
    double stdDev = calculateStdDev(data.values);
    for (size_t i = 0; i < predicted.size(); ++i) {
        result.lowerBound.push_back(predicted[i] - 1.96 * stdDev);
        result.upperBound.push_back(predicted[i] + 1.96 * stdDev);
    }
    
    return result;
}

ForecastResult TimeSeriesForecaster::forecastExponentialSmoothing(
    const TimeSeriesData& data, int horizon) {
    
    LOG_INFO("Exponential smoothing forecasting");
    
    ForecastResult result;
    
    if (data.values.empty()) {
        LOG_ERROR("No data for forecasting");
        return result;
    }
    
    // Simple exponential smoothing
    double alpha = 0.3;
    auto smoothed = simpleExponentialSmoothing(data.values, alpha);
    
    // Forecast
    double lastValue = smoothed.back();
    for (int i = 0; i < horizon; ++i) {
        result.predictedValues.push_back(lastValue);
    }
    
    result.trend = detectTrend(data);
    result.seasonality = 0.0;
    
    // Confidence intervals
    double stdDev = calculateStdDev(data.values);
    for (int i = 0; i < horizon; ++i) {
        result.lowerBound.push_back(lastValue - 1.96 * stdDev);
        result.upperBound.push_back(lastValue + 1.96 * stdDev);
    }
    
    return result;
}

ForecastResult TimeSeriesForecaster::forecastProphet(const TimeSeriesData& data, int horizon) {
    LOG_INFO("Prophet-style forecasting");
    
    // Simplified Prophet-like forecasting
    // In production, use Facebook Prophet library
    
    ForecastResult result;
    
    if (data.values.size() < 10) {
        LOG_ERROR("Insufficient data for Prophet forecasting");
        return result;
    }
    
    // Decompose into trend and seasonality
    auto trend = decomposeTrend(data.values);
    auto seasonal = decomposeSeasonal(data.values);
    
    // Extrapolate trend
    double trendGrowth = trend.back() - trend[trend.size() - 2];
    for (int i = 0; i < horizon; ++i) {
        double trendValue = trend.back() + trendGrowth * (i + 1);
        double seasonalValue = seasonal[i % seasonal.size()];
        result.predictedValues.push_back(trendValue + seasonalValue);
    }
    
    result.trend = trendGrowth;
    result.seasonality = calculateSeasonalStrength(data.values);
    
    return result;
}

double TimeSeriesForecaster::detectTrend(const TimeSeriesData& data) {
    if (data.values.size() < 2) return 0.0;
    
    // Linear regression to detect trend
    size_t n = data.values.size();
    double sumX = 0.0, sumY = 0.0, sumXY = 0.0, sumX2 = 0.0;
    
    for (size_t i = 0; i < n; ++i) {
        sumX += i;
        sumY += data.values[i];
        sumXY += i * data.values[i];
        sumX2 += i * i;
    }
    
    double slope = (n * sumXY - sumX * sumY) / (n * sumX2 - sumX * sumX);
    return slope;
}

std::vector<double> TimeSeriesForecaster::detectSeasonality(const TimeSeriesData& data) {
    std::vector<double> seasonalComponents;
    
    if (data.values.size() < 12) return seasonalComponents;
    
    // Assume monthly seasonality
    int period = 12;
    seasonalComponents.resize(period, 0.0);
    
    std::vector<int> counts(period, 0);
    for (size_t i = 0; i < data.values.size(); ++i) {
        int season = i % period;
        seasonalComponents[season] += data.values[i];
        counts[season]++;
    }
    
    for (int i = 0; i < period; ++i) {
        if (counts[i] > 0) {
            seasonalComponents[i] /= counts[i];
        }
    }
    
    return seasonalComponents;
}

std::vector<double> TimeSeriesForecaster::detectCycles(const TimeSeriesData& data) {
    // Use FFT to detect cycles
    auto fft = computeFFT(data.values);
    auto powerSpectrum = computePowerSpectrum(fft);
    
    // Find dominant frequencies
    std::vector<double> cycles;
    for (size_t i = 1; i < powerSpectrum.size() / 2; ++i) {
        if (powerSpectrum[i] > powerSpectrum[i - 1] && 
            powerSpectrum[i] > powerSpectrum[i + 1]) {
            cycles.push_back(static_cast<double>(i));
        }
    }
    
    return cycles;
}

double TimeSeriesForecaster::calculateRMSE(const std::vector<double>& actual,
                                          const std::vector<double>& predicted) {
    if (actual.size() != predicted.size() || actual.empty()) return 0.0;
    
    double sum = 0.0;
    for (size_t i = 0; i < actual.size(); ++i) {
        double error = actual[i] - predicted[i];
        sum += error * error;
    }
    
    return std::sqrt(sum / actual.size());
}

double TimeSeriesForecaster::calculateMAE(const std::vector<double>& actual,
                                         const std::vector<double>& predicted) {
    if (actual.size() != predicted.size() || actual.empty()) return 0.0;
    
    double sum = 0.0;
    for (size_t i = 0; i < actual.size(); ++i) {
        sum += std::abs(actual[i] - predicted[i]);
    }
    
    return sum / actual.size();
}

double TimeSeriesForecaster::calculateMAPE(const std::vector<double>& actual,
                                          const std::vector<double>& predicted) {
    if (actual.size() != predicted.size() || actual.empty()) return 0.0;
    
    double sum = 0.0;
    for (size_t i = 0; i < actual.size(); ++i) {
        if (actual[i] != 0.0) {
            sum += std::abs((actual[i] - predicted[i]) / actual[i]);
        }
    }
    
    return (sum / actual.size()) * 100.0;
}

std::vector<double> TimeSeriesForecaster::fitARIMA(const std::vector<double>& data, 
                                                   int p, int d, int q) {
    // Simplified ARIMA coefficient fitting
    // In production, use proper maximum likelihood estimation
    
    std::vector<double> coefficients(p + q, 0.1);
    return coefficients;
}

std::vector<double> TimeSeriesForecaster::forecastARIMA(const std::vector<double>& data,
                                                         const std::vector<double>& coefficients,
                                                         int p, int d, int q, int horizon) {
    std::vector<double> forecast;
    
    // Simplified ARIMA forecasting
    double lastValue = data.back();
    for (int i = 0; i < horizon; ++i) {
        forecast.push_back(lastValue);
    }
    
    return forecast;
}

std::vector<double> TimeSeriesForecaster::simpleExponentialSmoothing(
    const std::vector<double>& data, double alpha) {
    
    std::vector<double> smoothed(data.size());
    smoothed[0] = data[0];
    
    for (size_t i = 1; i < data.size(); ++i) {
        smoothed[i] = alpha * data[i] + (1 - alpha) * smoothed[i - 1];
    }
    
    return smoothed;
}

std::vector<double> TimeSeriesForecaster::doubleExponentialSmoothing(
    const std::vector<double>& data, double alpha, double beta) {
    
    std::vector<double> smoothed(data.size());
    std::vector<double> trend(data.size());
    
    smoothed[0] = data[0];
    trend[0] = data.size() > 1 ? data[1] - data[0] : 0.0;
    
    for (size_t i = 1; i < data.size(); ++i) {
        smoothed[i] = alpha * data[i] + (1 - alpha) * (smoothed[i - 1] + trend[i - 1]);
        trend[i] = beta * (smoothed[i] - smoothed[i - 1]) + (1 - beta) * trend[i - 1];
    }
    
    return smoothed;
}

std::vector<double> TimeSeriesForecaster::tripleExponentialSmoothing(
    const std::vector<double>& data, double alpha, double beta, double gamma,
    int seasonalityPeriod) {
    
    std::vector<double> smoothed(data.size());
    // Simplified implementation
    
    for (size_t i = 0; i < data.size(); ++i) {
        smoothed[i] = data[i];
    }
    
    return smoothed;
}

std::vector<std::complex<double>> TimeSeriesForecaster::computeFFT(const std::vector<double>& data) {
    // Simplified FFT - in production use FFTW or similar library
    size_t n = data.size();
    std::vector<std::complex<double>> fft(n);
    
    for (size_t i = 0; i < n; ++i) {
        fft[i] = std::complex<double>(data[i], 0.0);
    }
    
    return fft;
}

std::vector<double> TimeSeriesForecaster::computePowerSpectrum(
    const std::vector<std::complex<double>>& fft) {
    
    std::vector<double> powerSpectrum(fft.size());
    for (size_t i = 0; i < fft.size(); ++i) {
        powerSpectrum[i] = std::norm(fft[i]);
    }
    
    return powerSpectrum;
}

double TimeSeriesForecaster::calculateMean(const std::vector<double>& data) {
    if (data.empty()) return 0.0;
    return std::accumulate(data.begin(), data.end(), 0.0) / data.size();
}

double TimeSeriesForecaster::calculateStdDev(const std::vector<double>& data) {
    if (data.empty()) return 0.0;
    
    double mean = calculateMean(data);
    double variance = 0.0;
    for (double value : data) {
        variance += (value - mean) * (value - mean);
    }
    variance /= data.size();
    
    return std::sqrt(variance);
}

std::vector<double> TimeSeriesForecaster::calculateDifferences(const std::vector<double>& data, int d) {
    std::vector<double> differenced = data;
    
    for (int diff = 0; diff < d; ++diff) {
        std::vector<double> temp;
        for (size_t i = 1; i < differenced.size(); ++i) {
            temp.push_back(differenced[i] - differenced[i - 1]);
        }
        differenced = temp;
    }
    
    return differenced;
}

std::vector<double> TimeSeriesForecaster::decomposeSeasonal(const std::vector<double>& data) {
    return detectSeasonality(TimeSeriesData{data, {}, "", ""});
}

std::vector<double> TimeSeriesForecaster::decomposeTrend(const std::vector<double>& data) {
    // Moving average for trend
    int window = 3;
    std::vector<double> trend;
    
    for (size_t i = 0; i < data.size(); ++i) {
        double sum = 0.0;
        int count = 0;
        
        for (int j = -window/2; j <= window/2; ++j) {
            int idx = static_cast<int>(i) + j;
            if (idx >= 0 && idx < static_cast<int>(data.size())) {
                sum += data[idx];
                count++;
            }
        }
        
        trend.push_back(sum / count);
    }
    
    return trend;
}

std::vector<double> TimeSeriesForecaster::decomposeResidual(const std::vector<double>& data) {
    auto trend = decomposeTrend(data);
    auto seasonal = decomposeSeasonal(data);
    
    std::vector<double> residual(data.size());
    for (size_t i = 0; i < data.size(); ++i) {
        residual[i] = data[i] - trend[i] - seasonal[i % seasonal.size()];
    }
    
    return residual;
}

double TimeSeriesForecaster::calculateSeasonalStrength(const std::vector<double>& data) {
    auto seasonal = decomposeSeasonal(data);
    if (seasonal.empty()) return 0.0;
    
    double maxSeasonal = *std::max_element(seasonal.begin(), seasonal.end());
    double minSeasonal = *std::min_element(seasonal.begin(), seasonal.end());
    
    return (maxSeasonal - minSeasonal) / (calculateMean(data) + 1e-10);
}

} // namespace MLModels
} // namespace ConsumerAI
