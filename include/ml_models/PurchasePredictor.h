#pragma once

#include <string>
#include <vector>
#include <map>
#include "../preprocessing/DataPreprocessor.h"

namespace ConsumerAI {
namespace MLModels {

struct PredictionResult {
    std::string consumerId;
    double purchaseProbability;
    std::string predictedCategory;
    double predictedSpending;
    std::map<std::string, double> categoryProbabilities;
    int timeToNextPurchase; // in days
    double confidence;
};

class PurchasePredictor {
public:
    PurchasePredictor();
    ~PurchasePredictor();

    // Model training and prediction
    bool train(const std::vector<ProcessedData>& trainingData);
    PredictionResult predict(const ProcessedData& consumerData);
    std::vector<PredictionResult> predictBatch(
        const std::vector<ProcessedData>& consumerData);
    
    // Model evaluation
    double calculateAccuracy(const std::vector<PredictionResult>& predictions,
                            const std::vector<ProcessedData>& actualData);
    std::map<std::string, double> evaluateMetrics(
        const std::vector<PredictionResult>& predictions,
        const std::vector<ProcessedData>& actualData);
    
    // Model management
    bool saveModel(const std::string& modelPath);
    bool loadModel(const std::string& modelPath);
    void setModelType(const std::string& modelType);

private:
    std::string modelType_;
    bool isTrained_;
    std::vector<double> modelWeights_;
    std::map<std::string, double> categoryThresholds_;
    
    double sigmoid(double x);
    std::vector<double> forwardPass(const std::vector<double>& features);
    void backpropagate(const std::vector<double>& features, 
                      double target, double learningRate);
};

} // namespace MLModels
} // namespace ConsumerAI
