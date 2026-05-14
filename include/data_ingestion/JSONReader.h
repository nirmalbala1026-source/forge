#pragma once

#include <string>
#include <vector>
#include <fstream>
#include "../data_ingestion/DataIngestion.h"

namespace ConsumerAI {
namespace DataIngestion {

class JSONReader {
public:
    JSONReader();
    ~JSONReader();

    std::vector<ConsumerData> readFile(const std::string& filePath);
    std::vector<ConsumerData> parseString(const std::string& jsonString);

private:
    ConsumerData parseConsumer(const std::string& jsonStr);
    std::string extractValue(const std::string& json, const std::string& key);
    std::vector<std::string> extractArray(const std::string& json, 
                                         const std::string& key);
    std::map<std::string, double> extractPreferences(const std::string& json);
};

} // namespace DataIngestion
} // namespace ConsumerAI
