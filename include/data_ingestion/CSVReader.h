#pragma once

#include <string>
#include <vector>
#include <fstream>
#include <sstream>
#include "../data_ingestion/DataIngestion.h"

namespace ConsumerAI {
namespace DataIngestion {

class CSVReader {
public:
    CSVReader();
    ~CSVReader();

    std::vector<ConsumerData> readFile(const std::string& filePath);
    bool setDelimiter(char delimiter);
    bool hasHeader() const { return hasHeader_; }
    void setHasHeader(bool hasHeader) { hasHeader_ = hasHeader; }

private:
    ConsumerData parseLine(const std::string& line, 
                          const std::vector<std::string>& headers);
    std::vector<std::string> splitLine(const std::string& line);
    std::vector<std::string> extractHeaders(const std::string& firstLine);

    char delimiter_;
    bool hasHeader_;
};

} // namespace DataIngestion
} // namespace ConsumerAI
