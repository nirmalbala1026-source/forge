#pragma once

#include <string>
#include <vector>
#include <map>
#include <set>

namespace ConsumerAI {
namespace TrendAnalysis {

struct Pattern {
    std::string patternId;
    std::string type; // "seasonal", "cyclical", "trend", "anomaly"
    std::string description;
    std::vector<double> signature;
    double confidence;
    std::string frequency; // "daily", "weekly", "monthly", "quarterly"
    std::map<std::string, double> attributes;
};

class PatternDetector {
public:
    PatternDetector();
    ~PatternDetector();

    // Pattern detection
    std::vector<Pattern> detectPatterns(const std::vector<double>& data);
    std::vector<Pattern> detectSeasonalPatterns(const std::vector<double>& data);
    std::vector<Pattern> detectCyclicalPatterns(const std::vector<double>& data);
    std::vector<Pattern> detectAnomalies(const std::vector<double>& data);
    
    // Pattern matching
    bool matchPattern(const std::vector<double>& data, const Pattern& pattern);
    std::vector<Pattern> findSimilarPatterns(
        const std::vector<double>& data,
        const std::vector<Pattern>& patternLibrary);
    
    // Pattern library management
    void addToPatternLibrary(const Pattern& pattern);
    std::vector<Pattern> getPatternLibrary() const;
    void clearPatternLibrary();

private:
    std::vector<Pattern> patternLibrary_;
    
    // Autocorrelation for pattern detection
    std::vector<double> calculateAutocorrelation(const std::vector<double>& data);
    std::vector<int> findPeaks(const std::vector<double>& data);
    
    // Fourier-based detection
    std::vector<double> calculatePowerSpectrum(const std::vector<double>& data);
    std::vector<double> detectDominantFrequencies(
        const std::vector<double>& powerSpectrum);
    
    // Statistical pattern detection
    double calculatePeriodogram(const std::vector<double>& data, int frequency);
    std::vector<double> calculateMovingAverage(const std::vector<double>& data, int window);
    std::vector<double> calculateZScores(const std::vector<double>& data);
};

} // namespace TrendAnalysis
} // namespace ConsumerAI
