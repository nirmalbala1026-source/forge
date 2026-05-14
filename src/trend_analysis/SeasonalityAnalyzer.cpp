#include "trend_analysis/SeasonalityAnalyzer.h"
#include "utils/Logger.h"
#include <algorithm>
#include <cmath>

namespace ConsumerAI {
namespace TrendAnalysis {

SeasonalityAnalyzer::SeasonalityAnalyzer() {
    initializeFestivalCalendar();
    LOG_INFO("SeasonalityAnalyzer initialized");
}

SeasonalityAnalyzer::~SeasonalityAnalyzer() {
    LOG_INFO("SeasonalityAnalyzer destroyed");
}

std::vector<SeasonalComponent> SeasonalityAnalyzer::analyzeSeasonality(
    const TimeSeriesData& data) {
    
    LOG_INFO("Analyzing seasonality for " + data.category);
    
    std::vector<SeasonalComponent> components;
    
    // Detect seasonal patterns
    auto seasonalIndices = calculateSeasonalIndices(data.values, 12); // Monthly
    
    SeasonalComponent component;
    component.season = "annual";
    component.seasonalFactors = seasonalIndices;
    component.amplitude = calculateSeasonalStrength(data.values);
    
    // Identify peak periods
    for (size_t i = 0; i < seasonalIndices.size(); ++i) {
        if (seasonalIndices[i] > 1.1) {
            component.peakPeriods.push_back("Month " + std::to_string(i + 1));
        }
    }
    
    component.affectedCategories.push_back(data.category);
    components.push_back(component);
    
    return components;
}

std::map<std::string, std::vector<SeasonalComponent>> 
SeasonalityAnalyzer::analyzeCategorySeasonality(
    const std::map<std::string, TimeSeriesData>& categoryData) {
    
    LOG_INFO("Analyzing category seasonality");
    
    std::map<std::string, std::vector<SeasonalComponent>> categorySeasonality;
    
    for (const auto& [category, data] : categoryData) {
        categorySeasonality[category] = analyzeSeasonality(data);
    }
    
    return categorySeasonality;
}

std::vector<FestivalImpact> SeasonalityAnalyzer::analyzeFestivalImpact(
    const TimeSeriesData& data) {
    
    LOG_INFO("Analyzing festival impact");
    
    std::vector<FestivalImpact> impacts;
    
    for (const auto& [festivalName, impact] : festivalCalendar_) {
        // Check if festival period affects the data
        // In production, match timestamps with festival dates
        
        FestivalImpact festivalImpact = impact;
        festivalImpact.overallSalesIncrease = 0.15; // Default 15% increase
        
        impacts.push_back(festivalImpact);
    }
    
    return impacts;
}

std::map<std::string, FestivalImpact> SeasonalityAnalyzer::getFestivalCalendar() {
    return festivalCalendar_;
}

std::map<std::string, std::vector<SeasonalComponent>> 
SeasonalityAnalyzer::analyzeRegionalSeasonality(
    const std::map<std::string, TimeSeriesData>& regionalData) {
    
    LOG_INFO("Analyzing regional seasonality");
    
    std::map<std::string, std::vector<SeasonalComponent>> regionalSeasonality;
    
    for (const auto& [region, data] : regionalData) {
        regionalSeasonality[region] = analyzeSeasonality(data);
    }
    
    return regionalSeasonality;
}

std::vector<double> SeasonalityAnalyzer::decomposeSeasonal(const std::vector<double>& data) {
    if (data.size() < 12) return data;
    
    return calculateSeasonalIndices(data, 12);
}

std::vector<double> SeasonalityAnalyzer::decomposeTrend(const std::vector<double>& data) {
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

std::vector<double> SeasonalityAnalyzer::decomposeResidual(const std::vector<double>& data) {
    auto trend = decomposeTrend(data);
    auto seasonal = decomposeSeasonal(data);
    
    std::vector<double> residual(data.size());
    for (size_t i = 0; i < data.size(); ++i) {
        residual[i] = data[i] - trend[i] - seasonal[i % seasonal.size()];
    }
    
    return residual;
}

void SeasonalityAnalyzer::initializeFestivalCalendar() {
    // Initialize Indian festival calendar
    
    FestivalImpact diwali;
    diwali.festivalName = "Diwali";
    diwali.dates = {"October-November"};
    diwali.categoryImpacts = {"sweets", "gifts", "home_decor", "apparel"};
    diwali.overallSalesIncrease = 0.25;
    diwali.region = "All India";
    festivalCalendar_["diwali"] = diwali;
    
    FestivalImpact holi;
    holi.festivalName = "Holi";
    holi.dates = {"March"};
    holi.categoryImpacts = {"colors", "sweets", "beverages"};
    holi.overallSalesIncrease = 0.15;
    holi.region = "North India";
    festivalCalendar_["holi"] = holi;
    
    FestivalImpact navratri;
    navratri.festivalName = "Navratri";
    navratri.dates = {"September-October"};
    navratri.categoryImpacts = {"apparel", "food", "decorations"};
    navratri.overallSalesIncrease = 0.20;
    navratri.region = "West India";
    festivalCalendar_["navratri"] = navratri;
    
    FestivalImpact pongal;
    pongal.festivalName = "Pongal";
    pongal.dates = {"January"};
    pongal.categoryImpacts = {"food", "sweets", "gifts"};
    pongal.overallSalesIncrease = 0.18;
    pongal.region = "South India";
    festivalCalendar_["pongal"] = pongal;
    
    FestivalImpact eid;
    eid.festivalName = "Eid";
    eid.dates = {"Varies"};
    eid.categoryImpacts = {"food", "apparel", "gifts"};
    eid.overallSalesIncrease = 0.20;
    eid.region = "All India";
    festivalCalendar_["eid"] = eid;
    
    FestivalImpact christmas;
    christmas.festivalName = "Christmas";
    christmas.dates = {"December"};
    christmas.categoryImpacts = {"gifts", "decorations", "food"};
    christmas.overallSalesIncrease = 0.22;
    christmas.region = "All India";
    festivalCalendar_["christmas"] = christmas;
    
    LOG_INFO("Festival calendar initialized with " + 
             std::to_string(festivalCalendar_.size()) + " festivals");
}

std::vector<double> SeasonalityAnalyzer::calculateSeasonalIndices(
    const std::vector<double>& data, int period) {
    
    if (data.size() < static_cast<size_t>(period)) {
        return std::vector<double>(period, 1.0);
    }
    
    std::vector<double> indices(period, 0.0);
    std::vector<int> counts(period, 0);
    
    // Calculate centered moving average
    auto trend = decomposeTrend(data);
    
    // Calculate seasonal ratios
    for (size_t i = 0; i < data.size(); ++i) {
        if (trend[i] > 0) {
            int season = i % period;
            indices[season] += data[i] / trend[i];
            counts[season]++;
        }
    }
    
    // Average seasonal indices
    for (int i = 0; i < period; ++i) {
        if (counts[i] > 0) {
            indices[i] /= counts[i];
        }
    }
    
    // Normalize to average 1.0
    double mean = std::accumulate(indices.begin(), indices.end(), 0.0) / period;
    for (double& index : indices) {
        index /= mean;
    }
    
    return indices;
}

double SeasonalityAnalyzer::calculateSeasonalStrength(const std::vector<double>& data) {
    auto seasonal = decomposeSeasonal(data);
    if (seasonal.empty()) return 0.0;
    
    double maxSeasonal = *std::max_element(seasonal.begin(), seasonal.end());
    double minSeasonal = *std::min_element(seasonal.begin(), seasonal.end());
    
    double mean = std::accumulate(data.begin(), data.end(), 0.0) / data.size();
    
    return (maxSeasonal - minSeasonal) / (mean + 1e-10);
}

std::vector<double> SeasonalityAnalyzer::applyHoltWinters(
    const std::vector<double>& data, 
    double alpha, double beta, double gamma, int period) {
    
    // Holt-Winters triple exponential smoothing
    std::vector<double> smoothed(data.size());
    
    if (data.size() < static_cast<size_t>(period)) {
        return data;
    }
    
    // Initialize level, trend, and seasonal components
    std::vector<double> level(data.size());
    std::vector<double> trend(data.size());
    std::vector<double> seasonal(data.size());
    
    // Initial values
    level[0] = data[0];
    trend[0] = (data[period] - data[0]) / period;
    
    for (int i = 0; i < period; ++i) {
        seasonal[i] = data[i] / level[0];
    }
    
    // Holt-Winters equations
    for (size_t i = 1; i < data.size(); ++i) {
        int s = i % period;
        
        level[i] = alpha * (data[i] / seasonal[s]) + (1 - alpha) * (level[i-1] + trend[i-1]);
        trend[i] = beta * (level[i] - level[i-1]) + (1 - beta) * trend[i-1];
        seasonal[i] = gamma * (data[i] / level[i]) + (1 - gamma) * seasonal[s];
        
        smoothed[i] = (level[i] + trend[i]) * seasonal[i];
    }
    
    return smoothed;
}

std::string SeasonalityAnalyzer::identifyIndianSeason(const std::string& date) {
    // Simplified season identification based on month
    // In production, parse actual date
    
    if (date.find("Mar") != std::string::npos || date.find("Apr") != std::string::npos ||
        date.find("May") != std::string::npos) {
        return "summer";
    } else if (date.find("Jun") != std::string::npos || date.find("Jul") != std::string::npos ||
               date.find("Aug") != std::string::npos || date.find("Sep") != std::string::npos) {
        return "monsoon";
    } else if (date.find("Oct") != std::string::npos || date.find("Nov") != std::string::npos ||
               date.find("Dec") != std::string::npos || date.find("Jan") != std::string::npos ||
               date.find("Feb") != std::string::npos) {
        return "winter";
    }
    
    return "unknown";
}

bool SeasonalityAnalyzer::isFestivalPeriod(const std::string& date) {
    // Check if date falls within any festival period
    for (const auto& [name, impact] : festivalCalendar_) {
        for (const auto& festivalDate : impact.dates) {
            if (date.find(festivalDate) != std::string::npos) {
                return true;
            }
        }
    }
    return false;
}

} // namespace TrendAnalysis
} // namespace ConsumerAI
