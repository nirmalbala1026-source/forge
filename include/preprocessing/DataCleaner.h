#pragma once

#include <string>
#include <vector>
#include "../data_ingestion/DataIngestion.h"

namespace ConsumerAI {
namespace Preprocessing {

class DataCleaner {
public:
    DataCleaner();
    ~DataCleaner();

    // Data validation and cleaning
    std::vector<ConsumerData> removeDuplicates(
        const std::vector<ConsumerData>& data);
    std::vector<ConsumerData> removeOutliers(
        const std::vector<ConsumerData>& data, const std::string& field);
    std::vector<ConsumerData> fillMissingValues(
        const std::vector<ConsumerData>& data, const std::string& strategy);
    
    // Data quality checks
    bool isValidConsumer(const ConsumerData& data);
    double calculateDataQuality(const std::vector<ConsumerData>& data);
    std::map<std::string, int> getFieldCompleteness(
        const std::vector<ConsumerData>& data);
    
    // Anomaly detection
    std::vector<ConsumerData> detectAnomalies(
        const std::vector<ConsumerData>& data);
    std::vector<size_t> getAnomalyIndices() const { return anomalyIndices_; }

private:
    std::vector<size_t> anomalyIndices_;
    
    bool isOutlier(double value, const std::vector<double>& values, 
                   double threshold = 3.0);
    double calculateMedian(std::vector<double> values);
    double calculateMean(const std::vector<double>& values);
    double calculateStdDev(const std::vector<double>& values, double mean);
};

} // namespace Preprocessing
} // namespace ConsumerAI
