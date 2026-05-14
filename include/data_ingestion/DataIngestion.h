#pragma once

#include <string>
#include <vector>
#include <memory>
#include <map>
#include "CSVReader.h"
#include "JSONReader.h"
#include "DatabaseConnector.h"

namespace ConsumerAI {
namespace DataIngestion {

struct ConsumerData {
    std::string consumerId;
    std::string region;
    std::string city;
    int age;
    std::string gender;
    double income;
    std::vector<std::string> purchaseHistory;
    std::map<std::string, double> preferences;
    std::string timestamp;
};

class DataIngestion {
public:
    DataIngestion();
    ~DataIngestion();

    // Initialize data sources
    bool initialize(const std::string& configPath);
    
    // Load data from various sources
    std::vector<ConsumerData> loadFromCSV(const std::string& filePath);
    std::vector<ConsumerData> loadFromJSON(const std::string& filePath);
    std::vector<ConsumerData> loadFromDatabase(const std::string& query);
    
    // Combine data from multiple sources
    std::vector<ConsumerData> mergeDataSources(
        const std::vector<std::vector<ConsumerData>>& dataSources);
    
    // Validate data integrity
    bool validateData(const ConsumerData& data);
    std::vector<ConsumerData> filterInvalidData(
        const std::vector<ConsumerData>& data);
    
    // Get statistics
    size_t getTotalRecords() const { return totalRecords_; }
    std::map<std::string, size_t> getSourceBreakdown() const;

private:
    std::unique_ptr<CSVReader> csvReader_;
    std::unique_ptr<JSONReader> jsonReader_;
    std::unique_ptr<DatabaseConnector> dbConnector_;
    
    size_t totalRecords_;
    std::map<std::string, size_t> sourceBreakdown_;
    
    bool isConfigured_;
};

} // namespace DataIngestion
} // namespace ConsumerAI
