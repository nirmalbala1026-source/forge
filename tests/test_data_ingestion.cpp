#include "data_ingestion/DataIngestion.h"
#include "data_ingestion/CSVReader.h"
#include <cassert>

void test_data_ingestion() {
    using namespace ConsumerAI::DataIngestion;
    
    // Test CSV Reader initialization
    CSVReader reader;
    assert(reader.hasHeader() == true);
    
    // Test Data Ingestion initialization
    DataIngestion ingestion;
    assert(ingestion.getTotalRecords() == 0);
    
    // Test consumer data validation
    ConsumerData validConsumer;
    validConsumer.consumerId = "TEST001";
    validConsumer.region = "north";
    validConsumer.age = 30;
    validConsumer.income = 50000;
    validConsumer.gender = "male";
    
    assert(ingestion.validateData(validConsumer) == true);
    
    // Test invalid consumer data
    ConsumerData invalidConsumer;
    invalidConsumer.consumerId = "";
    invalidConsumer.age = -5;
    invalidConsumer.income = -1000;
    
    assert(ingestion.validateData(invalidConsumer) == false);
    
    std::cout << "Data ingestion tests completed" << std::endl;
}
