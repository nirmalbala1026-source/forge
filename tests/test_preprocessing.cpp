#include "preprocessing/DataPreprocessor.h"
#include "preprocessing/DataCleaner.h"
#include "data_ingestion/DataIngestion.h"
#include <cassert>

void test_preprocessing() {
    using namespace ConsumerAI::Preprocessing;
    using namespace ConsumerAI::DataIngestion;
    
    // Test Data Preprocessor initialization
    DataPreprocessor preprocessor;
    
    // Create sample data
    std::vector<ConsumerData> rawData;
    ConsumerData consumer;
    consumer.consumerId = "TEST001";
    consumer.region = "north";
    consumer.age = 30;
    consumer.income = 50000;
    consumer.gender = "male";
    rawData.push_back(consumer);
    
    // Test preprocessing
    auto processedData = preprocessor.process(rawData);
    assert(processedData.size() == 1);
    assert(processedData[0].consumerId == "TEST001");
    
    // Test age group calculation
    assert(preprocessor.calculateAgeGroup(20) == 1);
    assert(preprocessor.calculateAgeGroup(30) == 2);
    assert(preprocessor.calculateAgeGroup(40) == 3);
    
    // Test Data Cleaner
    DataCleaner cleaner;
    assert(cleaner.isValidConsumer(consumer) == true);
    
    std::cout << "Preprocessing tests completed" << std::endl;
}
