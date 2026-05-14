#include "ml_models/PurchasePredictor.h"
#include "ml_models/RandomForest.h"
#include "ml_models/NeuralNetwork.h"
#include "preprocessing/DataPreprocessor.h"
#include "data_ingestion/DataIngestion.h"
#include <cassert>

void test_ml_models() {
    using namespace ConsumerAI::MLModels;
    using namespace ConsumerAI::Preprocessing;
    using namespace ConsumerAI::DataIngestion;
    
    // Test Purchase Predictor
    PurchasePredictor predictor;
    assert(predictor.getModelType() == "logistic");
    
    // Create training data
    std::vector<ProcessedData> trainingData;
    ProcessedData data;
    data.consumerId = "TEST001";
    data.features = {0.5, 0.3, 0.7, 0.2};
    data.normalizedIncome = 50000;
    trainingData.push_back(data);
    
    // Test training
    predictor.train(trainingData);
    
    // Test prediction
    auto prediction = predictor.predict(data);
    assert(prediction.consumerId == "TEST001");
    assert(prediction.purchaseProbability >= 0.0 && prediction.purchaseProbability <= 1.0);
    
    // Test Random Forest
    RandomForest rf(10, 5);
    rf.setNTrees(10);
    rf.setMaxDepth(5);
    
    // Test Neural Network
    std::vector<int> layerSizes = {4, 8, 4, 1};
    NeuralNetwork nn(layerSizes);
    nn.setActivationFunction("relu");
    nn.setLossFunction("mse");
    
    std::cout << "ML Models tests completed" << std::endl;
}
