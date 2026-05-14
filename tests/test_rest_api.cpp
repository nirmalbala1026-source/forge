#include "api/RestAPIServer.h"
#include "trend_analysis/TrendDetector.h"
#include "recommendation/InnovationEngine.h"
#include <cassert>
#include <iostream>
#include <thread>
#include <chrono>

void test_rest_api() {
    using namespace ConsumerAI::API;
    using namespace ConsumerAI::TrendAnalysis;
    using namespace ConsumerAI::Recommendation;
    
    std::cout << "Testing RestAPIServer..." << std::endl;
    
    // Test 1: Initialize server
    RestAPIServer server;
    server.setPort(8081); // Use different port for testing
    server.setHost("127.0.0.1");
    server.setAPIKey("test-api-key-12345");
    
    std::cout << "✓ RestAPIServer initialized" << std::endl;
    
    // Test 2: Thread pool initialization
    server.setThreadCount(4);
    std::cout << "✓ Thread pool configured" << std::endl;
    
    // Test 3: Set components
    auto trendDetector = std::make_shared<TrendDetector>();
    trendDetector->initializeDatabase("test_trend_signals.db");
    server.setTrendDetector(trendDetector);
    
    auto innovationEngine = std::make_shared<InnovationEngine>();
    innovationEngine->loadCostMargins("data/margins.csv");
    innovationEngine->initializeDatabase("test_innovation_recommendations.db");
    server.setInnovationEngine(innovationEngine);
    
    std::cout << "✓ Components set" << std::endl;
    
    // Test 4: Start server
    bool started = server.start();
    assert(started == true);
    std::cout << "✓ Server started" << std::endl;
    
    // Give server time to fully start
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    
    // Test 5: Health response serialization
    HealthResponse health;
    health.status = "ok";
    health.uptime_seconds = 100;
    std::string healthJson = health.toJSON();
    assert(healthJson.find("\"status\":\"ok\"") != std::string::npos);
    assert(healthJson.find("\"uptime_seconds\":100") != std::string::npos);
    std::cout << "✓ Health response serialization works" << std::endl;
    
    // Test 6: Purchase prediction request parsing
    PurchasePredictionRequest predRequest = PurchasePredictionRequest::fromJSON(
        "{\"consumer_features\":[0.5,0.3,0.7,0.2]}");
    assert(predRequest.consumer_features.size() == 4);
    assert(predRequest.consumer_features[0] == 0.5);
    std::cout << "✓ Purchase prediction request parsing works" << std::endl;
    
    // Test 7: Purchase prediction response serialization
    PurchasePredictionResponse predResponse;
    predResponse.probability = 0.85;
    predResponse.segment_id = "youth_urban";
    std::string predJson = predResponse.toJSON();
    assert(predJson.find("\"probability\":0.85") != std::string::npos);
    assert(predJson.find("\"segment_id\":\"youth_urban\"") != std::string::npos);
    std::cout << "✓ Purchase prediction response serialization works" << std::endl;
    
    // Test 8: Ingest sales response serialization
    IngestSalesResponse ingestResponse;
    ingestResponse.rows_processed = 100;
    ingestResponse.errors = 2;
    ingestResponse.message = "Processing complete";
    std::string ingestJson = ingestResponse.toJSON();
    assert(ingestJson.find("\"rows_processed\":100") != std::string::npos);
    assert(ingestJson.find("\"errors\":2") != std::string::npos);
    std::cout << "✓ Ingest sales response serialization works" << std::endl;
    
    // Test 9: Error response serialization
    ErrorResponse errorResponse;
    errorResponse.error = "Invalid request";
    errorResponse.code = 400;
    std::string errorJson = errorResponse.toJSON();
    assert(errorJson.find("\"error\":\"Invalid request\"") != std::string::npos);
    assert(errorJson.find("\"code\":400") != std::string::npos);
    std::cout << "✓ Error response serialization works" << std::endl;
    
    // Test 10: Server running status
    assert(server.isRunning() == true);
    std::cout << "✓ Server running status correct" << std::endl;
    
    // Test 11: Stop server
    bool stopped = server.stop();
    assert(stopped == true);
    std::cout << "✓ Server stopped" << std::endl;
    
    // Test 12: Server not running after stop
    assert(server.isRunning() == false);
    std::cout << "✓ Server stopped status correct" << std::endl;
    
    // Test 13: Restart server
    started = server.start();
    assert(started == true);
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    std::cout << "✓ Server restarted" << std::endl;
    
    // Test 14: Change port
    server.setPort(8082);
    server.stop();
    std::this_thread::sleep_for(std::chrono::milliseconds(200));
    started = server.start();
    assert(started == true);
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    std::cout << "✓ Port change works" << std::endl;
    
    // Test 15: Final cleanup
    server.stop();
    std::cout << "✓ Server cleanup complete" << std::endl;
    
    std::cout << "\nAll RestAPIServer tests passed!" << std::endl;
}
