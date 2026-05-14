#pragma once

#include <string>
#include <vector>
#include <map>
#include "../ml_models/TimeSeriesForecaster.h"

namespace ConsumerAI {
namespace TrendAnalysis {

struct SeasonalComponent {
    std::string season; // "summer", "monsoon", "winter", "festival"
    std::vector<double> seasonalFactors;
    double amplitude;
    double phase;
    std::vector<std::string> peakPeriods;
    std::vector<std::string> affectedCategories;
};

struct FestivalImpact {
    std::string festivalName;
    std::vector<std::string> dates;
    std::map<std::string, double> categoryImpacts;
    double overallSalesIncrease;
    std::string region;
};

class SeasonalityAnalyzer {
public:
    SeasonalityAnalyzer();
    ~SeasonalityAnalyzer();

    // Seasonality analysis
    std::vector<SeasonalComponent> analyzeSeasonality(
        const TimeSeriesData& data);
    std::map<std::string, std::vector<SeasonalComponent>> 
        analyzeCategorySeasonality(
            const std::map<std::string, TimeSeriesData>& categoryData);
    
    // Indian festival analysis
    std::vector<FestivalImpact> analyzeFestivalImpact(
        const TimeSeriesData& data);
    std::map<std::string, FestivalImpact> getFestivalCalendar();
    
    // Regional seasonality
    std::map<std::string, std::vector<SeasonalComponent>> 
        analyzeRegionalSeasonality(
            const std::map<std::string, TimeSeriesData>& regionalData);
    
    // Seasonal decomposition
    std::vector<double> decomposeSeasonal(const std::vector<double>& data);
    std::vector<double> decomposeTrend(const std::vector<double>& data);
    std::vector<double> decomposeResidual(const std::vector<double>& data);

private:
    std::map<std::string, FestivalImpact> festivalCalendar_;
    
    void initializeFestivalCalendar();
    std::vector<double> calculateSeasonalIndices(
        const std::vector<double>& data, int period);
    double calculateSeasonalStrength(const std::vector<double>& data);
    std::vector<double> applyHoltWinters(
        const std::vector<double>& data, 
        double alpha, double beta, double gamma, int period);
    
    // Indian-specific seasons
    std::string identifyIndianSeason(const std::string& date);
    bool isFestivalPeriod(const std::string& date);
};

} // namespace TrendAnalysis
} // namespace ConsumerAI
