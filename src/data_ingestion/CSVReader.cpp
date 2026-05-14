#include "data_ingestion/CSVReader.h"
#include "utils/Logger.h"
#include <algorithm>

namespace ConsumerAI {
namespace DataIngestion {

CSVReader::CSVReader() : delimiter_(','), hasHeader_(true) {
    LOG_INFO("CSVReader initialized");
}

CSVReader::~CSVReader() {
    LOG_INFO("CSVReader destroyed");
}

std::vector<ConsumerData> CSVReader::readFile(const std::string& filePath) {
    LOG_INFO("Reading CSV file: " + filePath);
    
    std::vector<ConsumerData> data;
    std::ifstream file(filePath);
    
    if (!file.is_open()) {
        LOG_ERROR("Failed to open CSV file: " + filePath);
        return data;
    }
    
    std::string line;
    std::vector<std::string> headers;
    int lineNum = 0;
    
    while (std::getline(file, line)) {
        lineNum++;
        
        if (line.empty()) continue;
        
        if (lineNum == 1 && hasHeader_) {
            headers = extractHeaders(line);
            continue;
        }
        
        try {
            ConsumerData consumer = parseLine(line, headers);
            data.push_back(consumer);
        } catch (const std::exception& e) {
            LOG_WARNING("Failed to parse line " + std::to_string(lineNum) + ": " + e.what());
        }
    }
    
    file.close();
    LOG_INFO("Read " + std::to_string(data.size()) + " consumer records from CSV");
    
    return data;
}

bool CSVReader::setDelimiter(char delimiter) {
    delimiter_ = delimiter;
    return true;
}

ConsumerData CSVReader::parseLine(const std::string& line, 
                                  const std::vector<std::string>& headers) {
    ConsumerData consumer;
    auto values = splitLine(line);
    
    // Map values to consumer data structure
    // Expected headers: consumerId, region, city, age, gender, income, purchaseHistory, timestamp
    for (size_t i = 0; i < headers.size() && i < values.size(); ++i) {
        const std::string& header = headers[i];
        const std::string& value = values[i];
        
        if (header == "consumerId" || header == "id") {
            consumer.consumerId = value;
        } else if (header == "region") {
            consumer.region = value;
        } else if (header == "city") {
            consumer.city = value;
        } else if (header == "age") {
            consumer.age = std::stoi(value);
        } else if (header == "gender") {
            consumer.gender = value;
        } else if (header == "income") {
            consumer.income = std::stod(value);
        } else if (header == "timestamp") {
            consumer.timestamp = value;
        } else if (header == "purchaseHistory") {
            // Parse comma-separated purchase history
            consumer.purchaseHistory = splitLine(value);
        }
    }
    
    return consumer;
}

std::vector<std::string> CSVReader::splitLine(const std::string& line) {
    std::vector<std::string> tokens;
    std::stringstream ss(line);
    std::string token;
    
    while (std::getline(ss, token, delimiter_)) {
        // Remove quotes if present
        if (!token.empty() && token.front() == '"' && token.back() == '"') {
            token = token.substr(1, token.length() - 2);
        }
        tokens.push_back(token);
    }
    
    return tokens;
}

std::vector<std::string> CSVReader::extractHeaders(const std::string& firstLine) {
    auto headers = splitLine(firstLine);
    
    // Convert headers to lowercase for consistency
    for (auto& header : headers) {
        std::transform(header.begin(), header.end(), header.begin(), ::tolower);
    }
    
    return headers;
}

} // namespace DataIngestion
} // namespace ConsumerAI
