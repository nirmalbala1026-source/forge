#include "ml_models/PurchasePredictor.h"
#include "utils/Logger.h"
#include <algorithm>
#include <cmath>
#include <random>

namespace ConsumerAI {
namespace MLModels {

PurchasePredictor::PurchasePredictor() : isTrained_(false), modelType_("logistic") {
    LOG_INFO("PurchasePredictor initialized");
}

PurchasePredictor::~PurchasePredictor() {
    LOG_INFO("PurchasePredictor destroyed");
}

bool PurchasePredictor::train(const std::vector<ProcessedData>& trainingData) {
    LOG_INFO("Training purchase predictor with " + std::to_string(trainingData.size()) + " samples");
    
    if (trainingData.empty()) {
        LOG_ERROR("No training data provided");
        return false;
    }
    
    // Initialize model weights
    size_t numFeatures = trainingData[0].features.size();
    modelWeights_.resize(numFeatures, 0.0);
    
    // Simple logistic regression training using gradient descent
    double learningRate = 0.01;
    int epochs = 1000;
    
    for (int epoch = 0; epoch < epochs; ++epoch) {
        double totalError = 0.0;
        
        for (const auto& sample : trainingData) {
            double prediction = forwardPass(sample.features);
            double target = sample.normalizedIncome > 50000 ? 1.0 : 0.0; // Binary classification
            
            double error = target - prediction;
            totalError += error * error;
            
            // Update weights
            for (size_t i = 0; i < modelWeights_.size(); ++i) {
                modelWeights_[i] += learningRate * error * sample.features[i];
            }
        }
        
        if (epoch % 100 == 0) {
            LOG_INFO("Epoch " + std::to_string(epoch) + ", Error: " + std::to_string(totalError));
        }
    }
    
    isTrained_ = true;
    LOG_INFO("Training complete");
    return true;
}

PredictionResult PurchasePredictor::predict(const ProcessedData& consumerData) {
    PredictionResult result;
    result.consumerId = consumerData.consumerId;
    
    if (!isTrained_) {
        LOG_WARNING("Model not trained, returning default prediction");
        result.purchaseProbability = 0.5;
        result.confidence = 0.0;
        return result;
    }
    
    double score = forwardPass(consumerData.features);
    result.purchaseProbability = sigmoid(score);
    result.confidence = std::abs(result.purchaseProbability - 0.5) * 2.0;
    
    // Predict category based on preferences
    if (!consumerData.preferenceScores.empty()) {
        auto maxIt = std::max_element(
            consumerData.preferenceScores.begin(),
            consumerData.preferenceScores.end(),
            [](const auto& a, const auto& b) { return a.second < b.second; });
        result.predictedCategory = maxIt->first;
    }
    
    result.predictedSpending = consumerData.normalizedIncome * result.purchaseProbability;
    result.timeToNextPurchase = static_cast<int>(30.0 / result.purchaseProbability);
    
    return result;
}

std::vector<PredictionResult> PurchasePredictor::predictBatch(
    const std::vector<ProcessedData>& consumerData) {
    
    LOG_INFO("Predicting for " + std::to_string(consumerData.size()) + " consumers");
    
    std::vector<PredictionResult> results;
    for (const auto& consumer : consumerData) {
        results.push_back(predict(consumer));
    }
    
    return results;
}

double PurchasePredictor::calculateAccuracy(
    const std::vector<PredictionResult>& predictions,
    const std::vector<ProcessedData>& actualData) {
    
    if (predictions.size() != actualData.size()) {
        LOG_ERROR("Prediction and actual data sizes don't match");
        return 0.0;
    }
    
    int correct = 0;
    for (size_t i = 0; i < predictions.size(); ++i) {
        bool predictedPurchase = predictions[i].purchaseProbability > 0.5;
        bool actualPurchase = actualData[i].normalizedIncome > 50000;
        
        if (predictedPurchase == actualPurchase) {
            correct++;
        }
    }
    
    return static_cast<double>(correct) / predictions.size();
}

std::map<std::string, double> PurchasePredictor::evaluateMetrics(
    const std::vector<PredictionResult>& predictions,
    const std::vector<ProcessedData>& actualData) {
    
    std::map<std::string, double> metrics;
    
    int truePositive = 0, trueNegative = 0, falsePositive = 0, falseNegative = 0;
    
    for (size_t i = 0; i < predictions.size(); ++i) {
        bool predictedPurchase = predictions[i].purchaseProbability > 0.5;
        bool actualPurchase = actualData[i].normalizedIncome > 50000;
        
        if (predictedPurchase && actualPurchase) truePositive++;
        else if (!predictedPurchase && !actualPurchase) trueNegative++;
        else if (predictedPurchase && !actualPurchase) falsePositive++;
        else falseNegative++;
    }
    
    double precision = truePositive + falsePositive > 0 
        ? static_cast<double>(truePositive) / (truePositive + falsePositive) 
        : 0.0;
    double recall = truePositive + falseNegative > 0 
        ? static_cast<double>(truePositive) / (truePositive + falseNegative) 
        : 0.0;
    double f1Score = precision + recall > 0 
        ? 2.0 * precision * recall / (precision + recall) 
        : 0.0;
    
    metrics["accuracy"] = calculateAccuracy(predictions, actualData);
    metrics["precision"] = precision;
    metrics["recall"] = recall;
    metrics["f1_score"] = f1Score;
    
    return metrics;
}

bool PurchasePredictor::saveModel(const std::string& modelPath) {
    LOG_INFO("Saving model to: " + modelPath);
    
    std::ofstream file(modelPath);
    if (!file.is_open()) {
        LOG_ERROR("Failed to open model file for writing");
        return false;
    }
    
    file << modelType_ << "\n";
    file << isTrained_ << "\n";
    file << modelWeights_.size() << "\n";
    for (double weight : modelWeights_) {
        file << weight << "\n";
    }
    
    file.close();
    LOG_INFO("Model saved successfully");
    return true;
}

bool PurchasePredictor::loadModel(const std::string& modelPath) {
    LOG_INFO("Loading model from: " + modelPath);
    
    std::ifstream file(modelPath);
    if (!file.is_open()) {
        LOG_ERROR("Failed to open model file for reading");
        return false;
    }
    
    file >> modelType_;
    file >> isTrained_;
    
    size_t weightCount;
    file >> weightCount;
    
    modelWeights_.resize(weightCount);
    for (size_t i = 0; i < weightCount; ++i) {
        file >> modelWeights_[i];
    }
    
    file.close();
    LOG_INFO("Model loaded successfully");
    return true;
}

void PurchasePredictor::setModelType(const std::string& modelType) {
    modelType_ = modelType;
    LOG_INFO("Model type set to: " + modelType);
}

double PurchasePredictor::sigmoid(double x) {
    return 1.0 / (1.0 + std::exp(-x));
}

std::vector<double> PurchasePredictor::forwardPass(const std::vector<double>& features) {
    double sum = 0.0;
    for (size_t i = 0; i < std::min(features.size(), modelWeights_.size()); ++i) {
        sum += features[i] * modelWeights_[i];
    }
    return {sum};
}

void PurchasePredictor::backpropagate(const std::vector<double>& features, 
                                       double target, double learningRate) {
    double prediction = forwardPass(features)[0];
    double error = target - sigmoid(prediction);
    
    for (size_t i = 0; i < modelWeights_.size(); ++i) {
        if (i < features.size()) {
            modelWeights_[i] += learningRate * error * features[i];
        }
    }
}

} // namespace MLModels
} // namespace ConsumerAI
