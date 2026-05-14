#include "api/RestAPIServer.h"
#include "utils/Logger.h"
#include <httplib.h>
#include <sstream>
#include <iomanip>
#include <algorithm>

namespace ConsumerAI {
namespace API {

// JSON serialization implementations
std::string HealthResponse::toJSON() const {
    std::stringstream ss;
    ss << "{\"status\":\"" << status << "\","
       << "\"uptime_seconds\":" << uptime_seconds << "}";
    return ss.str();
}

PurchasePredictionRequest PurchasePredictionRequest::fromJSON(const std::string& json) {
    PurchasePredictionRequest request;
    
    // Simple JSON parsing for consumer_features array
    size_t featuresStart = json.find("[");
    size_t featuresEnd = json.find("]");
    
    if (featuresStart != std::string::npos && featuresEnd != std::string::npos) {
        std::string featuresStr = json.substr(featuresStart + 1, featuresEnd - featuresStart - 1);
        std::stringstream ss(featuresStr);
        std::string token;
        
        while (std::getline(ss, token, ',')) {
            try {
                request.consumer_features.push_back(std::stod(token));
            } catch (...) {
                // Skip invalid values
            }
        }
    }
    
    return request;
}

std::string PurchasePredictionResponse::toJSON() const {
    std::stringstream ss;
    ss << "{\"probability\":" << probability << ","
       << "\"segment_id\":\"" << segment_id << "\"";
    
    if (!error.empty()) {
        ss << ",\"error\":\"" << error << "\"";
    }
    
    ss << "}";
    return ss.str();
}

std::string IngestSalesResponse::toJSON() const {
    std::stringstream ss;
    ss << "{\"rows_processed\":" << rows_processed << ","
       << "\"errors\":" << errors << ","
       << "\"message\":\"" << message << "\"}";
    return ss.str();
}

std::string ErrorResponse::toJSON() const {
    std::stringstream ss;
    ss << "{\"error\":\"" << error << "\","
       << "\"code\":" << code << "}";
    return ss.str();
}

// ThreadPool implementation
ThreadPool::ThreadPool(size_t numThreads) : stop_(false) {
    for (size_t i = 0; i < numThreads; ++i) {
        workers_.emplace_back([this] {
            while (true) {
                std::function<void()> task;
                {
                    std::unique_lock<std::mutex> lock(queueMutex_);
                    condition_.wait(lock, [this] { return stop_ || !tasks_.empty(); });
                    
                    if (stop_ && tasks_.empty()) {
                        return;
                    }
                    
                    task = std::move(tasks_.front());
                    tasks_.pop();
                }
                
                task();
            }
        });
    }
    
    LOG_INFO("ThreadPool initialized with " + std::to_string(numThreads) + " threads");
}

ThreadPool::~ThreadPool() {
    shutdown();
}

void ThreadPool::enqueue(std::function<void()> task) {
    {
        std::unique_lock<std::mutex> lock(queueMutex_);
        if (stop_) {
            throw std::runtime_error("ThreadPool is stopped");
        }
        tasks_.emplace(std::move(task));
    }
    condition_.notify_one();
}

void ThreadPool::shutdown() {
    {
        std::unique_lock<std::mutex> lock(queueMutex_);
        stop_ = true;
    }
    condition_.notify_all();
    
    for (std::thread& worker : workers_) {
        if (worker.joinable()) {
            worker.join();
        }
    }
    
    workers_.clear();
    LOG_INFO("ThreadPool shutdown complete");
}

// RestAPIServer implementation
RestAPIServer::RestAPIServer() 
    : port_(8080), host_("0.0.0.0"), running_(false) {
    server_ = std::make_unique<httplib::Server>();
    startTime_ = std::chrono::steady_clock::now();
    
    size_t threadCount = std::thread::hardware_concurrency();
    if (threadCount == 0) threadCount = 4;
    threadPool_ = std::make_unique<ThreadPool>(threadCount);
    
    LOG_INFO("RestAPIServer initialized");
}

RestAPIServer::~RestAPIServer() {
    if (running_) {
        stop();
    }
    LOG_INFO("RestAPIServer destroyed");
}

void RestAPIServer::setPort(int port) {
    port_ = port;
    LOG_INFO("Port set to: " + std::to_string(port));
}

void RestAPIServer::setHost(const std::string& host) {
    host_ = host;
    LOG_INFO("Host set to: " + host);
}

void RestAPIServer::setAPIKey(const std::string& apiKey) {
    apiKey_ = apiKey;
    LOG_INFO("API key configured");
}

void RestAPIServer::setThreadCount(size_t count) {
    threadPool_ = std::make_unique<ThreadPool>(count);
    LOG_INFO("Thread count set to: " + std::to_string(count));
}

void RestAPIServer::setTrendDetector(std::shared_ptr<TrendAnalysis::TrendDetector> detector) {
    trendDetector_ = detector;
    LOG_INFO("TrendDetector set");
}

void RestAPIServer::setInnovationEngine(std::shared_ptr<Recommendation::InnovationEngine> engine) {
    innovationEngine_ = engine;
    LOG_INFO("InnovationEngine set");
}

bool RestAPIServer::start() {
    LOG_INFO("Starting REST API server on " + host_ + ":" + std::to_string(port_));
    
    setupMiddleware();
    registerEndpoints();
    
    running_ = true;
    startTime_ = std::chrono::steady_clock::now();
    
    // Start server in a separate thread
    std::thread serverThread([this]() {
        if (!server_->listen(host_.c_str(), port_)) {
            LOG_ERROR("Failed to start server");
            running_ = false;
        }
    });
    serverThread.detach();
    
    // Give server time to start
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    
    if (running_) {
        LOG_INFO("REST API server started successfully");
    }
    
    return running_;
}

bool RestAPIServer::stop() {
    LOG_INFO("Stopping REST API server");
    
    if (server_) {
        server_->stop();
    }
    
    if (threadPool_) {
        threadPool_->shutdown();
    }
    
    running_ = false;
    LOG_INFO("REST API server stopped");
    
    return true;
}

void RestAPIServer::setupMiddleware() {
    // Authentication middleware
    server_->set_pre_routing_handler([this](const httplib::Request& req, 
                                            httplib::Response& res) {
        if (!authenticateAPIKey(req, res)) {
            return false;
        }
        return true;
    });
    
    // Logging middleware
    server_->set_post_routing_handler([this](const httplib::Request& req, 
                                             httplib::Response& res) {
        auto now = std::chrono::steady_clock::now();
        auto latency = std::chrono::duration_cast<std::chrono::milliseconds>(
            now - startTime_);
        logRequest(req, res, latency);
    });
    
    LOG_INFO("Middleware setup complete");
}

bool RestAPIServer::authenticateAPIKey(const httplib::Request& req, httplib::Response& res) {
    // Skip auth for health endpoint
    if (req.path == "/api/v1/health") {
        return true;
    }
    
    auto it = req.headers.find("X-API-Key");
    if (it == req.headers.end()) {
        sendError(res, "Missing API key", 401);
        return false;
    }
    
    if (it->second != apiKey_) {
        sendError(res, "Invalid API key", 403);
        return false;
    }
    
    return true;
}

void RestAPIServer::logRequest(const httplib::Request& req, httplib::Response& res,
                               std::chrono::milliseconds latency) {
    std::stringstream ss;
    ss << req.method << " " << req.path 
       << " | Status: " << res.status 
       << " | Latency: " << latency.count() << "ms";
    
    LOG_INFO(ss.str());
}

void RestAPIServer::registerEndpoints() {
    // Global OPTIONS handler for CORS preflight
    server_->Options(".*", [](const httplib::Request& req, httplib::Response& res) {
        res.set_header("Access-Control-Allow-Origin", "*");
        res.set_header("Access-Control-Allow-Methods", "GET, POST, OPTIONS");
        res.set_header("Access-Control-Allow-Headers", "Content-Type, X-API-Key");
        res.status = 204;
    });

    // Health endpoint
    server_->Get("/api/v1/health", [this](const httplib::Request& req, httplib::Response& res) {
        handleHealth(req, res);
    });
    
    // Purchase prediction endpoint
    server_->Post("/api/v1/predict/purchase", [this](const httplib::Request& req, httplib::Response& res) {
        handlePredictPurchase(req, res);
    });
    
    // Trends endpoint
    server_->Get("/api/v1/trends", [this](const httplib::Request& req, httplib::Response& res) {
        handleGetTrends(req, res);
    });
    
    // Segments endpoint
    server_->Get("/api/v1/segments", [this](const httplib::Request& req, httplib::Response& res) {
        handleGetSegments(req, res);
    });
    
    // Recommendations endpoint
    server_->Get("/api/v1/recommendations", [this](const httplib::Request& req, httplib::Response& res) {
        handleGetRecommendations(req, res);
    });
    
    // Sales ingestion endpoint
    server_->Post("/api/v1/ingest/sales", [this](const httplib::Request& req, httplib::Response& res) {
        handleIngestSales(req, res);
    });
    
    LOG_INFO("Endpoints registered");
}

void RestAPIServer::handleHealth(const httplib::Request& req, httplib::Response& res) {
    HealthResponse health;
    health.status = "ok";
    health.uptime_seconds = getUptimeSeconds();
    
    sendJSON(res, health.toJSON());
}

void RestAPIServer::handlePredictPurchase(const httplib::Request& req, httplib::Response& res) {
    // Submit to thread pool
    threadPool_->enqueue([this, &res, body = req.body]() {
        try {
            PurchasePredictionRequest request = PurchasePredictionRequest::fromJSON(body);
            
            if (request.consumer_features.empty()) {
                sendError(res, "Invalid request: missing consumer_features", 400);
                return;
            }
            
            // In a real implementation, this would use the ML model
            PurchasePredictionResponse response;
            response.probability = 0.75; // Placeholder
            response.segment_id = "youth_urban"; // Placeholder
            
            sendJSON(res, response.toJSON());
            
        } catch (const std::exception& e) {
            sendError(res, std::string("Prediction error: ") + e.what(), 500);
        }
    });
}

void RestAPIServer::handleGetTrends(const httplib::Request& req, httplib::Response& res) {
    threadPool_->enqueue([this, &res, params = req.params]() {
        try {
            std::string region = getQueryParam(params, "region", "");
            int topN = std::stoi(getQueryParam(params, "top", "10"));
            
            if (!trendDetector_) {
                sendError(res, "TrendDetector not initialized", 503);
                return;
            }
            
            auto trends = trendDetector_->getTopTrends(topN, region);
            
            // Serialize trends to JSON
            std::stringstream ss;
            ss << "[";
            for (size_t i = 0; i < trends.size(); ++i) {
                const auto& trend = trends[i];
                ss << "{"
                   << "\"keyword\":\"" << trend.keyword << "\","
                   << "\"growth_rate\":" << trend.growth_rate << ","
                   << "\"spike_detected\":" << (trend.spike_detected ? "true" : "false") << ","
                   << "\"affected_states\":[";
                
                for (size_t j = 0; j < trend.affected_states.size(); ++j) {
                    ss << "\"" << trend.affected_states[j] << "\"";
                    if (j < trend.affected_states.size() - 1) ss << ",";
                }
                
                ss << "],"
                   << "\"first_detected_date\":\"" << trend.first_detected_date << "\","
                   << "\"confidence_score\":" << trend.confidence_score << ","
                   << "\"trend_type\":\"" << trend.trend_type << "\""
                   << "}";
                
                if (i < trends.size() - 1) ss << ",";
            }
            ss << "]";
            
            sendJSON(res, ss.str());
            
        } catch (const std::exception& e) {
            sendError(res, std::string("Trends error: ") + e.what(), 500);
        }
    });
}

void RestAPIServer::handleGetSegments(const httplib::Request& req, httplib::Response& res) {
    threadPool_->enqueue([this, &res]() {
        try {
            // Placeholder segment data
            std::stringstream ss;
            ss << "["
               << "{\"segment_id\":\"youth_urban\",\"segment_name\":\"Urban Youth\","
               << "\"segment_size\":25.0,\"demographic_profile\":\"18-30 urban professionals\","
               << "\"preferred_categories\":[\"personal_care\",\"food\",\"beverages\"],"
               << "\"avg_spending_power\":15000},"
               << "{\"segment_id\":\"middle_aged_family\",\"segment_name\":\"Middle-aged Families\","
               << "\"segment_size\":40.0,\"demographic_profile\":\"31-50 family oriented\","
               << "\"preferred_categories\":[\"food\",\"home_care\",\"groceries\"],"
               << "\"avg_spending_power\":25000}"
               << "]";
            
            sendJSON(res, ss.str());
            
        } catch (const std::exception& e) {
            sendError(res, std::string("Segments error: ") + e.what(), 500);
        }
    });
}

void RestAPIServer::handleGetRecommendations(const httplib::Request& req, httplib::Response& res) {
    threadPool_->enqueue([this, &res, params = req.params]() {
        try {
            std::string segment = getQueryParam(params, "segment", "");
            int topN = std::stoi(getQueryParam(params, "top", "5"));
            
            if (!innovationEngine_) {
                sendError(res, "InnovationEngine not initialized", 503);
                return;
            }
            
            auto recommendations = innovationEngine_->getRecommendations(segment, topN);
            
            // Serialize recommendations to JSON
            std::stringstream ss;
            ss << "[";
            for (size_t i = 0; i < recommendations.size(); ++i) {
                const auto& rec = recommendations[i];
                ss << "{"
                   << "\"idea_id\":\"" << rec.idea_id << "\","
                   << "\"target_segment_id\":\"" << rec.target_segment_id << "\","
                   << "\"suggested_category\":\"" << rec.suggested_category << "\","
                   << "\"key_ingredient_trend\":\"" << rec.key_ingredient_trend << "\","
                   << "\"price_tier\":\"" << rec.price_tier << "\","
                   << "\"suggested_mrp_range\":[" << rec.suggested_mrp_range.first 
                   << "," << rec.suggested_mrp_range.second << "],"
                   << "\"target_states\":[";
                
                for (size_t j = 0; j < rec.target_states.size(); ++j) {
                    ss << "\"" << rec.target_states[j] << "\"";
                    if (j < rec.target_states.size() - 1) ss << ",";
                }
                
                ss << "],"
                   << "\"rationale_text\":\"" << rec.rationale_text << "\","
                   << "\"score\":" << rec.score << ","
                   << "\"created_timestamp\":\"" << rec.created_timestamp << "\""
                   << "}";
                
                if (i < recommendations.size() - 1) ss << ",";
            }
            ss << "]";
            
            sendJSON(res, ss.str());
            
        } catch (const std::exception& e) {
            sendError(res, std::string("Recommendations error: ") + e.what(), 500);
        }
    });
}

void RestAPIServer::handleIngestSales(const httplib::Request& req, httplib::Response& res) {
    threadPool_->enqueue([this, &res, body = req.body, contentType = req.get_header_value("Content-Type")]() {
        try {
            IngestSalesResponse response;
            response.rows_processed = 0;
            response.errors = 0;
            
            // Check if CSV content
            if (contentType.find("text/csv") == std::string::npos && 
                contentType.find("application/csv") == std::string::npos) {
                response.message = "Invalid content type, expected CSV";
                response.errors = 1;
                sendJSON(res, response.toJSON());
                return;
            }
            
            // Parse CSV lines
            std::stringstream ss(body);
            std::string line;
            int lineNum = 0;
            
            while (std::getline(ss, line)) {
                lineNum++;
                
                // Skip header
                if (lineNum == 1) continue;
                
                // Skip empty lines
                if (line.empty()) continue;
                
                // Count fields (basic validation)
                int fieldCount = 0;
                std::stringstream lineSS(line);
                std::string field;
                while (std::getline(lineSS, field, ',')) {
                    fieldCount++;
                }
                
                if (fieldCount >= 3) {
                    response.rows_processed++;
                } else {
                    response.errors++;
                }
            }
            
            response.message = "CSV ingestion complete";
            
            sendJSON(res, response.toJSON());
            
        } catch (const std::exception& e) {
            sendError(res, std::string("Ingestion error: ") + e.what(), 500);
        }
    });
}

long RestAPIServer::getUptimeSeconds() const {
    auto now = std::chrono::steady_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::seconds>(now - startTime_);
    return duration.count();
}

std::string RestAPIServer::getQueryParam(const httplib::Request& req, const std::string& param,
                                          const std::string& defaultValue) {
    auto it = req.params.find(param);
    if (it != req.params.end()) {
        return it->second;
    }
    return defaultValue;
}

void RestAPIServer::sendJSON(httplib::Response& res, const std::string& json) {
    res.set_header("Content-Type", "application/json");
    res.set_header("Access-Control-Allow-Origin", "*");
    res.set_header("Access-Control-Allow-Methods", "GET, POST, OPTIONS");
    res.set_header("Access-Control-Allow-Headers", "Content-Type, X-API-Key");
    res.set_content(json.c_str(), json.length());
}

void RestAPIServer::sendError(httplib::Response& res, const std::string& message, int code) {
    ErrorResponse error;
    error.error = message;
    error.code = code;
    
    res.status = code;
    sendJSON(res, error.toJSON());
}

void RestAPIServer::sendOK(httplib::Response& res) {
    res.status = 200;
    res.set_content("{\"status\":\"ok\"}", 16);
    res.set_header("Content-Type", "application/json");
}

} // namespace API
} // namespace ConsumerAI
