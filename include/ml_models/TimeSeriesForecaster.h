#pragma once

#include <string>
#include <vector>
#include <map>
#include <complex>

namespace ConsumerAI {
namespace MLModels {

struct TimeSeriesData {
    std::vector<double> values;
    std::vector<std::string> timestamps;
    std::string category;
    std::string region;
};

struct ForecastResult {
    std::vector<double> predictedValues;
    std::vector<std::string> predictedTimestamps;
    double confidenceInterval;
    std::vector<double> lowerBound;
    std::vector<double> upperBound;
    double trend;
    double seasonality;
};

class TimeSeriesForecaster {
public:
    TimeSeriesForecaster();
    ~TimeSeriesForecaster();

    // Forecasting methods
    ForecastResult forecast(const TimeSeriesData& data, int horizon = 30);
    ForecastResult forecastARIMA(const TimeSeriesData& data, 
                                int p, int d, int q, int horizon);
    ForecastResult forecastExponentialSmoothing(
        const TimeSeriesData& data, int horizon);
    ForecastResult forecastProphet(const TimeSeriesData& data, int horizon);
    
    // Trend analysis
    double detectTrend(const TimeSeriesData& data);
    std::vector<double> detectSeasonality(const TimeSeriesData& data);
    std::vector<double> detectCycles(const TimeSeriesData& data);
    
    // Model evaluation
    double calculateRMSE(const std::vector<double>& actual,
                        const std::vector<double>& predicted);
    double calculateMAE(const std::vector<double>& actual,
                       const std::vector<double>& predicted);
    double calculateMAPE(const std::vector<double>& actual,
                        const std::vector<double>& predicted);

private:
    // ARIMA components
    std::vector<double> fitARIMA(const std::vector<double>& data, 
                                 int p, int d, int q);
    std::vector<double> forecastARIMA(const std::vector<double>& data,
                                      const std::vector<double>& coefficients,
                                      int p, int d, int q, int horizon);
    
    // Exponential smoothing
    std::vector<double> simpleExponentialSmoothing(
        const std::vector<double>& data, double alpha);
    std::vector<double> doubleExponentialSmoothing(
        const std::vector<double>& data, double alpha, double beta);
    std::vector<double> tripleExponentialSmoothing(
        const std::vector<double>& data, double alpha, double beta, double gamma,
        int seasonalityPeriod);
    
    // Fourier analysis for seasonality
    std::vector<std::complex<double>> computeFFT(const std::vector<double>& data);
    std::vector<double> computePowerSpectrum(
        const std::vector<std::complex<double>>& fft);
    
    // Statistical helpers
    double calculateMean(const std::vector<double>& data);
    double calculateStdDev(const std::vector<double>& data);
    std::vector<double> calculateDifferences(const std::vector<double>& data, int d);
};

} // namespace MLModels
} // namespace ConsumerAI
