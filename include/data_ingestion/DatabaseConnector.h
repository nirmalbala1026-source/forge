#pragma once

#include <string>
#include <vector>
#include "../data_ingestion/DataIngestion.h"

namespace ConsumerAI {
namespace DataIngestion {

struct DatabaseConfig {
    std::string host;
    int port;
    std::string database;
    std::string username;
    std::string password;
    std::string driver; // "mysql", "postgresql", "sqlite"
};

class DatabaseConnector {
public:
    DatabaseConnector();
    ~DatabaseConnector();

    bool connect(const DatabaseConfig& config);
    bool disconnect();
    std::vector<ConsumerData> executeQuery(const std::string& query);
    bool isConnected() const { return isConnected_; }

private:
    DatabaseConfig config_;
    bool isConnected_;
    void* connectionHandle_; // Generic handle for database connection

    ConsumerData parseRowFromResult(void* result);
};

} // namespace DataIngestion
} // namespace ConsumerAI
