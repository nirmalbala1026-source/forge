#pragma once

#include <string>
#include <memory>
#include <thread>
#include <mutex>
#include <queue>
#include <condition_variable>
#include <functional>
#include <chrono>
#include <atomic>
#include <map>
#include "../trend_analysis/TrendDetector.h"
#include "../recommendation/InnovationEngine.h"

// Forward declaration for cpp-httplib
namespace httplib {
    class Server;
    struct Request;
    struct Response;
}

namespace ConsumerAI {
namespace API {

struct HealthResponse {
    std::string status;
    long uptime_seconds;
    
    std::string toJSON() const;
};

struct PurchasePredictionRequest {
    std::vector<double> consumer_features;
    
    static PurchasePredictionRequest fromJSON(const std::string& json);
};

struct PurchasePredictionResponse {
    double probability;
    std::string segment_id;
    std::string error;
    
    std::string toJSON() const;
};

struct IngestSalesResponse {
    int rows_processed;
    int errors;
    std::string message;
    
    std::string toJSON() const;
};

struct ErrorResponse {
    std::string error;
    int code;
    
    std::string toJSON() const;
};

class ThreadPool {
public:
    ThreadPool(size_t numThreads);
    ~ThreadPool();
    
    void enqueue(std::function<void()> task);
    void shutdown();
    
private:
    std::vector<std::thread> workers_;
    std::queue<std::function<void()>> tasks_;
    std::mutex queueMutex_;
    std::condition_variable condition_;
    std::atomic<bool> stop_;
};

class RestAPIServer {
public:
    RestAPIServer();
    ~RestAPIServer();
    
    // Configuration
    void setPort(int port);
    void setHost(const std::string& host);
    void setAPIKey(const std::string& apiKey);
    void setThreadCount(size_t count);
    
    // Component injection
    void setTrendDetector(std::shared_ptr<TrendAnalysis::TrendDetector> detector);
    void setInnovationEngine(std::shared_ptr<Recommendation::InnovationEngine> engine);
    
    // Server control
    bool start();
    bool stop();
    bool isRunning() const { return running_; }
    
    // Endpoints
    void registerEndpoints();
    
private:
    // Server instance
    std::unique_ptr<httplib::Server> server_;
    int port_;
    std::string host_;
    std::string apiKey_;
    bool running_;
    
    // Thread pool
    std::unique_ptr<ThreadPool> threadPool_;
    
    // Components
    std::shared_ptr<TrendAnalysis::TrendDetector> trendDetector_;
    std::shared_ptr<Recommendation::InnovationEngine> innovationEngine_;
    
    // Timing
    std::chrono::steady_clock::time_point startTime_;
    
    // Middleware
    void setupMiddleware();
    bool authenticateAPIKey(const httplib::Request& req, httplib::Response& res);
    void logRequest(const httplib::Request& req, httplib::Response& res, 
                   std::chrono::milliseconds latency);
    
    // Endpoint handlers
    void handleHealth(const httplib::Request& req, httplib::Response& res);
    void handlePredictPurchase(const httplib::Request& req, httplib::Response& res);
    void handleGetTrends(const httplib::Request& req, httplib::Response& res);
    void handleGetSegments(const httplib::Request& req, httplib::Response& res);
    void handleGetRecommendations(const httplib::Request& req, httplib::Response& res);
    void handleIngestSales(const httplib::Request& req, httplib::Response& res);
    
    // Helper methods
    long getUptimeSeconds() const;
    std::string getQueryParam(const httplib::Request& req, const std::string& param, 
                              const std::string& defaultValue = "");
    void sendJSON(httplib::Response& res, const std::string& json);
    void sendError(httplib::Response& res, const std::string& message, int code = 500);
    void sendOK(httplib::Response& res);
};

} // namespace API
} // namespace ConsumerAI
