#include "data_ingestion/DataIngestion.h"
#include "utils/Logger.h"

namespace ConsumerAI {
namespace DataIngestion {

DataIngestion::DataIngestion() 
    : totalRecords_(0), isConfigured_(false) {
    csvReader_ = std::make_unique<CSVReader>();
    jsonReader_ = std::make_unique<JSONReader>();
    dbConnector_ = std::make_unique<DatabaseConnector>();
    
    LOG_INFO("DataIngestion initialized");
}

DataIngestion::~DataIngestion() {
    LOG_INFO("DataIngestion destroyed");
}

bool DataIngestion::initialize(const std::string& configPath) {
    LOG_INFO("Initializing DataIngestion with config: " + configPath);
    
    // Load configuration
    // In a real implementation, this would parse the config file
    // and configure the readers accordingly
    
    isConfigured_ = true;
    LOG_INFO("DataIngestion initialized successfully");
    return true;
}

std::vector<ConsumerData> DataIngestion::loadFromCSV(const std::string& filePath) {
    LOG_INFO("Loading data from CSV: " + filePath);
    
    auto data = csvReader_->readFile(filePath);
    totalRecords_ += data.size();
    sourceBreakdown_["csv"] = data.size();
    
    LOG_INFO("Loaded " + std::to_string(data.size()) + " records from CSV");
    return data;
}

std::vector<ConsumerData> DataIngestion::loadFromJSON(const std::string& filePath) {
    LOG_INFO("Loading data from JSON: " + filePath);
    
    auto data = jsonReader_->readFile(filePath);
    totalRecords_ += data.size();
    sourceBreakdown_["json"] = data.size();
    
    LOG_INFO("Loaded " + std::to_string(data.size()) + " records from JSON");
    return data;
}

std::vector<ConsumerData> DataIngestion::loadFromDatabase(const std::string& query) {
    LOG_INFO("Loading data from database with query");
    
    auto data = dbConnector_->executeQuery(query);
    totalRecords_ += data.size();
    sourceBreakdown_["database"] = data.size();
    
    LOG_INFO("Loaded " + std::to_string(data.size()) + " records from database");
    return data;
}

std::vector<ConsumerData> DataIngestion::mergeDataSources(
    const std::vector<std::vector<ConsumerData>>& dataSources) {
    
    LOG_INFO("Merging data from " + std::to_string(dataSources.size()) + " sources");
    
    std::vector<ConsumerData> mergedData;
    std::map<std::string, bool> consumerIds;
    
    for (const auto& source : dataSources) {
        for (const auto& consumer : source) {
            if (consumerIds.find(consumer.consumerId) == consumerIds.end()) {
                mergedData.push_back(consumer);
                consumerIds[consumer.consumerId] = true;
            }
        }
    }
    
    LOG_INFO("Merged data contains " + std::to_string(mergedData.size()) + " unique records");
    return mergedData;
}

bool DataIngestion::validateData(const ConsumerData& data) {
    // Basic validation
    if (data.consumerId.empty()) return false;
    if (data.age < 0 || data.age > 120) return false;
    if (data.income < 0) return false;
    if (data.region.empty()) return false;
    
    return true;
}

std::vector<ConsumerData> DataIngestion::filterInvalidData(
    const std::vector<ConsumerData>& data) {
    
    LOG_INFO("Filtering invalid data");
    
    std::vector<ConsumerData> validData;
    int invalidCount = 0;
    
    for (const auto& consumer : data) {
        if (validateData(consumer)) {
            validData.push_back(consumer);
        } else {
            invalidCount++;
        }
    }
    
    LOG_INFO("Filtered " + std::to_string(invalidCount) + " invalid records");
    LOG_INFO("Remaining valid records: " + std::to_string(validData.size()));
    
    return validData;
}

std::map<std::string, size_t> DataIngestion::getSourceBreakdown() const {
    return sourceBreakdown_;
}

} // namespace DataIngestion
} // namespace ConsumerAI
