#include "trend_analysis/PatternDetector.h"
#include "utils/Logger.h"
#include <algorithm>
#include <cmath>
#include <numeric>

namespace ConsumerAI {
namespace TrendAnalysis {

PatternDetector::PatternDetector() {
    LOG_INFO("PatternDetector initialized");
}

PatternDetector::~PatternDetector() {
    LOG_INFO("PatternDetector destroyed");
}

std::vector<Pattern> PatternDetector::detectPatterns(const std::vector<double>& data) {
    LOG_INFO("Detecting patterns in data series");
    
    std::vector<Pattern> allPatterns;
    
    auto seasonalPatterns = detectSeasonalPatterns(data);
    auto cyclicalPatterns = detectCyclicalPatterns(data);
    auto anomalies = detectAnomalies(data);
    
    allPatterns.insert(allPatterns.end(), seasonalPatterns.begin(), seasonalPatterns.end());
    allPatterns.insert(allPatterns.end(), cyclicalPatterns.begin(), cyclicalPatterns.end());
    allPatterns.insert(allPatterns.end(), anomalies.begin(), anomalies.end());
    
    LOG_INFO("Detected " + std::to_string(allPatterns.size()) + " patterns");
    return allPatterns;
}

std::vector<Pattern> PatternDetector::detectSeasonalPatterns(const std::vector<double>& data) {
    LOG_INFO("Detecting seasonal patterns");
    
    std::vector<Pattern> patterns;
    
    if (data.size() < 12) return patterns;
    
    auto autocorr = calculateAutocorrelation(data);
    auto peaks = findPeaks(autocorr);
    
    for (int peak : peaks) {
        if (peak > 2) { // Minimum seasonality period
            Pattern pattern;
            pattern.patternId = "seasonal_" + std::to_string(peak);
            pattern.type = "seasonal";
            pattern.description = "Seasonal pattern with period " + std::to_string(peak);
            pattern.frequency = peak == 12 ? "monthly" : 
                               peak == 52 ? "weekly" : "custom";
            pattern.confidence = autocorr[peak];
            
            patterns.push_back(pattern);
        }
    }
    
    return patterns;
}

std::vector<Pattern> PatternDetector::detectCyclicalPatterns(const std::vector<double>& data) {
    LOG_INFO("Detecting cyclical patterns");
    
    std::vector<Pattern> patterns;
    
    auto powerSpectrum = calculatePowerSpectrum(data);
    auto dominantFreqs = detectDominantFrequencies(powerSpectrum);
    
    for (double freq : dominantFreqs) {
        Pattern pattern;
        pattern.patternId = "cyclical_" + std::to_string(static_cast<int>(freq));
        pattern.type = "cyclical";
        pattern.description = "Cyclical pattern at frequency " + std::to_string(freq);
        pattern.confidence = powerSpectrum[static_cast<size_t>(freq)];
        
        patterns.push_back(pattern);
    }
    
    return patterns;
}

std::vector<Pattern> PatternDetector::detectAnomalies(const std::vector<double>& data) {
    LOG_INFO("Detecting anomalies");
    
    std::vector<Pattern> patterns;
    
    auto zScores = calculateZScores(data);
    
    for (size_t i = 0; i < zScores.size(); ++i) {
        if (std::abs(zScores[i]) > 3.0) { // 3-sigma rule
            Pattern pattern;
            pattern.patternId = "anomaly_" + std::to_string(i);
            pattern.type = "anomaly";
            pattern.description = "Anomaly detected at index " + std::to_string(i);
            pattern.confidence = std::min(1.0, std::abs(zScores[i]) / 3.0);
            pattern.attributes["value"] = data[i];
            pattern.attributes["z_score"] = zScores[i];
            
            patterns.push_back(pattern);
        }
    }
    
    return patterns;
}

bool PatternDetector::matchPattern(const std::vector<double>& data, const Pattern& pattern) {
    if (pattern.type == "seasonal") {
        auto autocorr = calculateAutocorrelation(data);
        int period = std::stoi(pattern.patternId.substr(pattern.patternId.find('_') + 1));
        
        if (period < static_cast<int>(autocorr.size())) {
            return autocorr[period] > 0.5;
        }
    }
    
    return false;
}

std::vector<Pattern> PatternDetector::findSimilarPatterns(
    const std::vector<double>& data,
    const std::vector<Pattern>& patternLibrary) {
    
    std::vector<Pattern> similarPatterns;
    
    for (const auto& pattern : patternLibrary) {
        if (matchPattern(data, pattern)) {
            similarPatterns.push_back(pattern);
        }
    }
    
    return similarPatterns;
}

void PatternDetector::addToPatternLibrary(const Pattern& pattern) {
    patternLibrary_.push_back(pattern);
    LOG_INFO("Added pattern to library: " + pattern.patternId);
}

std::vector<Pattern> PatternDetector::getPatternLibrary() const {
    return patternLibrary_;
}

void PatternDetector::clearPatternLibrary() {
    patternLibrary_.clear();
    LOG_INFO("Pattern library cleared");
}

std::vector<double> PatternDetector::calculateAutocorrelation(const std::vector<double>& data) {
    size_t n = data.size();
    std::vector<double> autocorr(n, 0.0);
    
    double mean = std::accumulate(data.begin(), data.end(), 0.0) / n;
    
    for (size_t lag = 0; lag < n; ++lag) {
        double sum = 0.0;
        for (size_t i = 0; i < n - lag; ++i) {
            sum += (data[i] - mean) * (data[i + lag] - mean);
        }
        
        double variance = 0.0;
        for (size_t i = 0; i < n; ++i) {
            variance += (data[i] - mean) * (data[i] - mean);
        }
        
        autocorr[lag] = variance > 0 ? sum / variance : 0.0;
    }
    
    return autocorr;
}

std::vector<int> PatternDetector::findPeaks(const std::vector<double>& data) {
    std::vector<int> peaks;
    
    if (data.size() < 3) return peaks;
    
    for (size_t i = 1; i < data.size() - 1; ++i) {
        if (data[i] > data[i - 1] && data[i] > data[i + 1] && data[i] > 0.3) {
            peaks.push_back(static_cast<int>(i));
        }
    }
    
    return peaks;
}

std::vector<double> PatternDetector::calculatePowerSpectrum(const std::vector<double>& data) {
    // Simplified power spectrum calculation
    size_t n = data.size();
    std::vector<double> powerSpectrum(n / 2, 0.0);
    
    // Use autocorrelation for power spectrum (Wiener-Khinchin theorem)
    auto autocorr = calculateAutocorrelation(data);
    
    for (size_t i = 0; i < powerSpectrum.size(); ++i) {
        powerSpectrum[i] = autocorr[i];
    }
    
    return powerSpectrum;
}

std::vector<double> PatternDetector::detectDominantFrequencies(
    const std::vector<double>& powerSpectrum) {
    
    std::vector<double> dominantFreqs;
    
    for (size_t i = 1; i < powerSpectrum.size() - 1; ++i) {
        if (powerSpectrum[i] > powerSpectrum[i - 1] && 
            powerSpectrum[i] > powerSpectrum[i + 1] && 
            powerSpectrum[i] > 0.2) {
            dominantFreqs.push_back(static_cast<double>(i));
        }
    }
    
    return dominantFreqs;
}

double PatternDetector::calculatePeriodogram(const std::vector<double>& data, int frequency) {
    // Simplified periodogram calculation
    if (data.empty()) return 0.0;
    
    size_t n = data.size();
    double sumCos = 0.0, sumSin = 0.0;
    
    for (size_t i = 0; i < n; ++i) {
        double angle = 2.0 * M_PI * frequency * i / n;
        sumCos += data[i] * std::cos(angle);
        sumSin += data[i] * std::sin(angle);
    }
    
    return (sumCos * sumCos + sumSin * sumSin) / n;
}

std::vector<double> PatternDetector::calculateMovingAverage(const std::vector<double>& data, int window) {
    std::vector<double> smoothed;
    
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
        
        smoothed.push_back(sum / count);
    }
    
    return smoothed;
}

std::vector<double> PatternDetector::calculateZScores(const std::vector<double>& data) {
    std::vector<double> zScores(data.size());
    
    double mean = std::accumulate(data.begin(), data.end(), 0.0) / data.size();
    
    double variance = 0.0;
    for (double value : data) {
        variance += (value - mean) * (value - mean);
    }
    variance /= data.size();
    double stdDev = std::sqrt(variance);
    
    for (size_t i = 0; i < data.size(); ++i) {
        zScores[i] = stdDev > 0 ? (data[i] - mean) / stdDev : 0.0;
    }
    
    return zScores;
}

} // namespace TrendAnalysis
} // namespace ConsumerAI
