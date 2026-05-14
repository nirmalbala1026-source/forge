#include "data_ingestion/JSONReader.h"
#include "utils/Logger.h"
#include <sstream>

namespace ConsumerAI {
namespace DataIngestion {

JSONReader::JSONReader() {
    LOG_INFO("JSONReader initialized");
}

JSONReader::~JSONReader() {
    LOG_INFO("JSONReader destroyed");
}

std::vector<ConsumerData> JSONReader::readFile(const std::string& filePath) {
    LOG_INFO("Reading JSON file: " + filePath);
    
    std::ifstream file(filePath);
    if (!file.is_open()) {
        LOG_ERROR("Failed to open JSON file: " + filePath);
        return {};
    }
    
    std::stringstream buffer;
    buffer << file.rdbuf();
    file.close();
    
    return parseString(buffer.str());
}

std::vector<ConsumerData> JSONReader::parseString(const std::string& jsonString) {
    LOG_INFO("Parsing JSON string");
    
    std::vector<ConsumerData> data;
    
    // Simple JSON parser for array of consumer objects
    // In production, use a proper JSON library like nlohmann/json
    
    size_t pos = 0;
    while ((pos = jsonString.find("{", pos)) != std::string::npos) {
        size_t endPos = jsonString.find("}", pos);
        if (endPos == std::string::npos) break;
        
        std::string consumerJson = jsonString.substr(pos, endPos - pos + 1);
        
        try {
            ConsumerData consumer = parseConsumer(consumerJson);
            data.push_back(consumer);
        } catch (const std::exception& e) {
            LOG_WARNING("Failed to parse consumer JSON: " + std::string(e.what()));
        }
        
        pos = endPos + 1;
    }
    
    LOG_INFO("Parsed " + std::to_string(data.size()) + " consumer records from JSON");
    return data;
}

ConsumerData JSONReader::parseConsumer(const std::string& jsonStr) {
    ConsumerData consumer;
    
    consumer.consumerId = extractValue(jsonStr, "consumerId");
    consumer.region = extractValue(jsonStr, "region");
    consumer.city = extractValue(jsonStr, "city");
    
    std::string ageStr = extractValue(jsonStr, "age");
    consumer.age = ageStr.empty() ? 0 : std::stoi(ageStr);
    
    consumer.gender = extractValue(jsonStr, "gender");
    
    std::string incomeStr = extractValue(jsonStr, "income");
    consumer.income = incomeStr.empty() ? 0.0 : std::stod(incomeStr);
    
    consumer.timestamp = extractValue(jsonStr, "timestamp");
    
    // Parse preferences
    consumer.preferences = extractPreferences(jsonStr);
    
    return consumer;
}

std::string JSONReader::extractValue(const std::string& json, const std::string& key) {
    std::string searchKey = "\"" + key + "\"";
    size_t keyPos = json.find(searchKey);
    
    if (keyPos == std::string::npos) return "";
    
    size_t colonPos = json.find(":", keyPos);
    if (colonPos == std::string::npos) return "";
    
    size_t valueStart = json.find_first_not_of(" \t\n\r", colonPos + 1);
    if (valueStart == std::string::npos) return "";
    
    if (json[valueStart] == '"') {
        // String value
        size_t valueEnd = json.find("\"", valueStart + 1);
        if (valueEnd == std::string::npos) return "";
        return json.substr(valueStart + 1, valueEnd - valueStart - 1);
    } else {
        // Number or boolean
        size_t valueEnd = json.find_first_of(",}", valueStart);
        if (valueEnd == std::string::npos) return json.substr(valueStart);
        return json.substr(valueStart, valueEnd - valueStart);
    }
}

std::vector<std::string> JSONReader::extractArray(const std::string& json, 
                                                  const std::string& key) {
    std::vector<std::string> result;
    std::string searchKey = "\"" + key + "\"";
    size_t keyPos = json.find(searchKey);
    
    if (keyPos == std::string::npos) return result;
    
    size_t arrayStart = json.find("[", keyPos);
    if (arrayStart == std::string::npos) return result;
    
    size_t arrayEnd = json.find("]", arrayStart);
    if (arrayEnd == std::string::npos) return result;
    
    std::string arrayContent = json.substr(arrayStart + 1, arrayEnd - arrayStart - 1);
    
    // Parse array elements
    size_t pos = 0;
    while (pos < arrayContent.length()) {
        size_t nextComma = arrayContent.find(",", pos);
        if (nextComma == std::string::npos) nextComma = arrayContent.length();
        
        std::string element = arrayContent.substr(pos, nextComma - pos);
        // Trim whitespace and quotes
        element.erase(0, element.find_first_not_of(" \t\n\r\""));
        element.erase(element.find_last_not_of(" \t\n\r\"") + 1);
        
        if (!element.empty()) {
            result.push_back(element);
        }
        
        pos = nextComma + 1;
    }
    
    return result;
}

std::map<std::string, double> JSONReader::extractPreferences(const std::string& json) {
    std::map<std::string, double> preferences;
    
    // Simple extraction of preference key-value pairs
    // In production, use proper JSON parsing
    
    size_t prefsPos = json.find("\"preferences\"");
    if (prefsPos == std::string::npos) return preferences;
    
    size_t objStart = json.find("{", prefsPos);
    if (objStart == std::string::npos) return preferences;
    
    size_t objEnd = json.find("}", objStart);
    if (objEnd == std::string::npos) return preferences;
    
    std::string prefsContent = json.substr(objStart + 1, objEnd - objStart - 1);
    
    // Parse key-value pairs
    size_t pos = 0;
    while (pos < prefsContent.length()) {
        size_t keyStart = prefsContent.find("\"", pos);
        if (keyStart == std::string::npos) break;
        
        size_t keyEnd = prefsContent.find("\"", keyStart + 1);
        if (keyEnd == std::string::npos) break;
        
        std::string key = prefsContent.substr(keyStart + 1, keyEnd - keyStart - 1);
        
        size_t colonPos = prefsContent.find(":", keyEnd);
        if (colonPos == std::string::npos) break;
        
        size_t valueStart = prefsContent.find_first_not_of(" \t", colonPos + 1);
        if (valueStart == std::string::npos) break;
        
        size_t valueEnd = prefsContent.find_first_of(",}", valueStart);
        if (valueEnd == std::string::npos) valueEnd = prefsContent.length();
        
        std::string valueStr = prefsContent.substr(valueStart, valueEnd - valueStart);
        double value = std::stod(valueStr);
        
        preferences[key] = value;
        pos = valueEnd + 1;
    }
    
    return preferences;
}

} // namespace DataIngestion
} // namespace ConsumerAI
