#pragma once

#include <string>
#include <vector>
#include <map>
#include <memory>
#include <functional>
#include "../preprocessing/DataPreprocessor.h"

namespace ConsumerAI {
namespace MLModels {

struct Layer {
    std::vector<std::vector<double>> weights;
    std::vector<double> biases;
    std::vector<double> activations;
    std::vector<double> gradients;
};

class NeuralNetwork {
public:
    NeuralNetwork(const std::vector<int>& layerSizes);
    ~NeuralNetwork();

    // Training
    bool train(const std::vector<std::vector<double>>& inputs,
              const std::vector<std::vector<double>>& targets,
              int epochs = 1000,
              double learningRate = 0.01,
              double batchSize = 32);
    
    // Prediction
    std::vector<double> predict(const std::vector<double>& input);
    std::vector<std::vector<double>> predictBatch(
        const std::vector<std::vector<double>>& inputs);
    
    // Configuration
    void setActivationFunction(const std::string& activation);
    void setLossFunction(const std::string& loss);
    
    // Model persistence
    bool saveModel(const std::string& modelPath);
    bool loadModel(const std::string& modelPath);

private:
    std::vector<Layer> layers_;
    std::function<double(double)> activation_;
    std::function<double(double)> activationDerivative_;
    std::function<double(double, double)> loss_;
    std::function<double(double, double)> lossDerivative_;
    
    void forwardPropagate(const std::vector<double>& input);
    void backpropagate(const std::vector<double>& target, 
                      double learningRate);
    void updateWeights(double learningRate);
    
    // Activation functions
    static double relu(double x);
    static double reluDerivative(double x);
    static double sigmoid(double x);
    static double sigmoidDerivative(double x);
    static double tanhActivation(double x);
    static double tanhDerivative(double x);
    
    // Loss functions
    static double meanSquaredError(double predicted, double target);
    static double meanSquaredErrorDerivative(double predicted, double target);
    static double crossEntropy(double predicted, double target);
    static double crossEntropyDerivative(double predicted, double target);
};

} // namespace MLModels
} // namespace ConsumerAI
