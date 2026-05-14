#include <iostream>
#include <cassert>

// Test declarations
void test_data_ingestion();
void test_preprocessing();
void test_ml_models();
void test_trend_analysis();
void test_recommendation();
void test_trend_detector();
void test_innovation_engine();
void test_rest_api();

int main() {
    std::cout << "Running ConsumerAI Tests..." << std::endl;
    
    try {
        test_data_ingestion();
        std::cout << "✓ Data Ingestion tests passed" << std::endl;
        
        test_preprocessing();
        std::cout << "✓ Preprocessing tests passed" << std::endl;
        
        test_ml_models();
        std::cout << "✓ ML Models tests passed" << std::endl;
        
        test_trend_analysis();
        std::cout << "✓ Trend Analysis tests passed" << std::endl;
        
        test_recommendation();
        std::cout << "✓ Recommendation tests passed" << std::endl;
        
        test_trend_detector();
        std::cout << "✓ Trend Detector tests passed" << std::endl;
        
        test_innovation_engine();
        std::cout << "✓ Innovation Engine tests passed" << std::endl;
        
        test_rest_api();
        std::cout << "✓ REST API tests passed" << std::endl;
        
        std::cout << "\nAll tests passed successfully!" << std::endl;
        return 0;
        
    } catch (const std::exception& e) {
        std::cerr << "Test failed: " << e.what() << std::endl;
        return 1;
    }
}
