#include "preprocessing/DataCleaner.h"
#include "utils/Logger.h"
#include <algorithm>
#include <unordered_set>
#include <cmath>

namespace ConsumerAI {
namespace Preprocessing {

DataCleaner::DataCleaner() {
    LOG_INFO("DataCleaner initialized");
}

DataCleaner::~DataCleaner() {
    LOG_INFO("DataCleaner destroyed");
}

std::vector<ConsumerData> DataCleaner::removeDuplicates(
    const std::vector<ConsumerData>& data) {
    
    LOG_INFO("Removing duplicate records");
    
    std::vector<ConsumerData> uniqueData;
    std::unordered_set<std::string> seenIds;
    
    for (const auto& consumer : data) {
        if (seenIds.find(consumer.consumerId) == seenIds.end()) {
            uniqueData.push_back(consumer);
            seenIds.insert(consumer.consumerId);
        }
    }
    
    LOG_INFO("Removed " + std::to_string(data.size() - uniqueData.size()) + " duplicates");
    return uniqueData;
}

std::vector<ConsumerData> DataCleaner::removeOutliers(
    const std::vector<ConsumerData>& data, const std::string& field) {
    
    LOG_INFO("Removing outliers for field: " + field);
    
    std::vector<ConsumerData> cleanedData = data;
    std::vector<double> values;
    
    // Extract values for the specified field
    for (const auto& consumer : data) {
        if (field == "age") {
            values.push_back(static_cast<double>(consumer.age));
        } else if (field == "income") {
            values.push_back(consumer.income);
        }
    }
    
    if (values.empty()) return data;
    
    // Calculate IQR
    std::sort(values.begin(), values.end());
    double q1 = values[values.size() / 4];
    double q3 = values[3 * values.size() / 4];
    double iqr = q3 - q1;
    double lowerBound = q1 - 1.5 * iqr;
    double upperBound = q3 + 1.5 * iqr;
    
    // Filter outliers
    std::vector<ConsumerData> filteredData;
    for (const auto& consumer : data) {
        double value = 0.0;
        if (field == "age") {
            value = static_cast<double>(consumer.age);
        } else if (field == "income") {
            value = consumer.income;
        }
        
        if (value >= lowerBound && value <= upperBound) {
            filteredData.push_back(consumer);
        }
    }
    
    LOG_INFO("Removed " + std::to_string(data.size() - filteredData.size()) + " outliers");
    return filteredData;
}

std::vector<ConsumerData> DataCleaner::fillMissingValues(
    const std::vector<ConsumerData>& data, const std::string& strategy) {
    
    LOG_INFO("Filling missing values with strategy: " + strategy);
    
    std::vector<ConsumerData> filledData = data;
    
    // Calculate median for income
    std::vector<double> incomes;
    for (const auto& consumer : data) {
        if (consumer.income > 0) {
            incomes.push_back(consumer.income);
        }
    }
    
    double medianIncome = 0.0;
    if (!incomes.empty()) {
        std::sort(incomes.begin(), incomes.end());
        medianIncome = incomes[incomes.size() / 2];
    }
    
    // Fill missing values
    for (auto& consumer : filledData) {
        if (consumer.income <= 0) {
            consumer.income = medianIncome;
        }
        if (consumer.age <= 0) {
            consumer.age = 30; // Default age
        }
        if (consumer.region.empty()) {
            consumer.region = "Unknown";
        }
    }
    
    LOG_INFO("Missing value filling complete");
    return filledData;
}

bool DataCleaner::isValidConsumer(const ConsumerData& data) {
    if (data.consumerId.empty()) return false;
    if (data.age < 0 || data.age > 120) return false;
    if (data.income < 0) return false;
    if (data.region.empty()) return false;
    return true;
}

double DataCleaner::calculateDataQuality(const std::vector<ConsumerData>& data) {
    if (data.empty()) return 0.0;
    
    int validCount = 0;
    for (const auto& consumer : data) {
        if (isValidConsumer(consumer)) {
            validCount++;
        }
    }
    
    return static_cast<double>(validCount) / data.size();
}

std::map<std::string, int> DataCleaner::getFieldCompleteness(
    const std::vector<ConsumerData>& data) {
    
    std::map<std::string, int> completeness;
    
    int consumerIdCount = 0, regionCount = 0, ageCount = 0, incomeCount = 0;
    
    for (const auto& consumer : data) {
        if (!consumer.consumerId.empty()) consumerIdCount++;
        if (!consumer.region.empty()) regionCount++;
        if (consumer.age > 0) ageCount++;
        if (consumer.income > 0) incomeCount++;
    }
    
    completeness["consumerId"] = consumerIdCount;
    completeness["region"] = regionCount;
    completeness["age"] = ageCount;
    completeness["income"] = incomeCount;
    
    return completeness;
}

std::vector<ConsumerData> DataCleaner::detectAnomalies(
    const std::vector<ConsumerData>& data) {
    
    LOG_INFO("Detecting anomalies");
    
    anomalyIndices_.clear();
    std::vector<ConsumerData> anomalies;
    
    // Detect anomalies based on income
    std::vector<double> incomes;
    for (const auto& consumer : data) {
        incomes.push_back(consumer.income);
    }
    
    double mean = calculateMean(incomes);
    double stdDev = calculateStdDev(incomes, mean);
    
    for (size_t i = 0; i < data.size(); ++i) {
        if (isOutlier(data[i].income, incomes, 3.0)) {
            anomalyIndices_.push_back(i);
            anomalies.push_back(data[i]);
        }
    }
    
    LOG_INFO("Detected " + std::to_string(anomalies.size()) + " anomalies");
    return anomalies;
}

bool DataCleaner::isOutlier(double value, const std::vector<double>& values, 
                            double threshold) {
    double mean = calculateMean(values);
    double stdDev = calculateStdDev(values, mean);
    
    if (stdDev == 0.0) return false;
    
    double zScore = std::abs(value - mean) / stdDev;
    return zScore > threshold;
}

double DataCleaner::calculateMedian(std::vector<double> values) {
    if (values.empty()) return 0.0;
    
    std::sort(values.begin(), values.end());
    return values[values.size() / 2];
}

double DataCleaner::calculateMean(const std::vector<double>& values) {
    if (values.empty()) return 0.0;
    
    double sum = std::accumulate(values.begin(), values.end(), 0.0);
    return sum / values.size();
}

double DataCleaner::calculateStdDev(const std::vector<double>& values, double mean) {
    if (values.empty()) return 0.0;
    
    double variance = 0.0;
    for (double value : values) {
        variance += (value - mean) * (value - mean);
    }
    variance /= values.size();
    
    return std::sqrt(variance);
}

} // namespace Preprocessing
} // namespace ConsumerAI
