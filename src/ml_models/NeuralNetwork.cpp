#include "ml_models/NeuralNetwork.h"
#include "utils/Logger.h"
#include <cmath>
#include <random>

namespace ConsumerAI {
namespace MLModels {

NeuralNetwork::NeuralNetwork(const std::vector<int>& layerSizes) {
    LOG_INFO("Initializing Neural Network with " + std::to_string(layerSizes.size()) + " layers");
    
    // Set default activation and loss functions
    activation_ = relu;
    activationDerivative_ = reluDerivative;
    loss_ = meanSquaredError;
    lossDerivative_ = meanSquaredErrorDerivative;
    
    // Initialize layers
    for (size_t i = 0; i < layerSizes.size(); ++i) {
        Layer layer;
        
        if (i < layerSizes.size() - 1) {
            // Initialize weights with Xavier initialization
            int inputSize = layerSizes[i];
            int outputSize = layerSizes[i + 1];
            double scale = std::sqrt(2.0 / (inputSize + outputSize));
            
            std::random_device rd;
            std::mt19937 gen(rd());
            std::normal_distribution<double> dist(0.0, scale);
            
            layer.weights.resize(inputSize, std::vector<double>(outputSize));
            for (int j = 0; j < inputSize; ++j) {
                for (int k = 0; k < outputSize; ++k) {
                    layer.weights[j][k] = dist(gen);
                }
            }
            
            layer.biases.resize(outputSize, 0.0);
        }
        
        layers_.push_back(layer);
    }
    
    LOG_INFO("Neural Network initialized");
}

NeuralNetwork::~NeuralNetwork() {
    LOG_INFO("Neural Network destroyed");
}

bool NeuralNetwork::train(const std::vector<std::vector<double>>& inputs,
                         const std::vector<std::vector<double>>& targets,
                         int epochs,
                         double learningRate,
                         double batchSize) {
    
    LOG_INFO("Training Neural Network for " + std::to_string(epochs) + " epochs");
    
    if (inputs.empty() || inputs.size() != targets.size()) {
        LOG_ERROR("Invalid training data");
        return false;
    }
    
    for (int epoch = 0; epoch < epochs; ++epoch) {
        double totalError = 0.0;
        
        for (size_t i = 0; i < inputs.size(); ++i) {
            forwardPropagate(inputs[i]);
            backpropagate(targets[i], learningRate);
            
            // Calculate error
            const auto& outputLayer = layers_.back();
            for (size_t j = 0; j < targets[i].size(); ++j) {
                double error = targets[i][j] - outputLayer.activations[j];
                totalError += error * error;
            }
        }
        
        if (epoch % 100 == 0) {
            LOG_INFO("Epoch " + std::to_string(epoch) + ", Error: " + std::to_string(totalError));
        }
    }
    
    LOG_INFO("Training complete");
    return true;
}

std::vector<double> NeuralNetwork::predict(const std::vector<double>& input) {
    forwardPropagate(input);
    return layers_.back().activations;
}

std::vector<std::vector<double>> NeuralNetwork::predictBatch(
    const std::vector<std::vector<double>>& inputs) {
    
    LOG_INFO("Predicting batch of " + std::to_string(inputs.size()) + " samples");
    
    std::vector<std::vector<double>> predictions;
    for (const auto& input : inputs) {
        predictions.push_back(predict(input));
    }
    
    return predictions;
}

void NeuralNetwork::setActivationFunction(const std::string& activation) {
    if (activation == "relu") {
        activation_ = relu;
        activationDerivative_ = reluDerivative;
    } else if (activation == "sigmoid") {
        activation_ = sigmoid;
        activationDerivative_ = sigmoidDerivative;
    } else if (activation == "tanh") {
        activation_ = tanhActivation;
        activationDerivative_ = tanhDerivative;
    }
    
    LOG_INFO("Activation function set to: " + activation);
}

void NeuralNetwork::setLossFunction(const std::string& loss) {
    if (loss == "mse") {
        loss_ = meanSquaredError;
        lossDerivative_ = meanSquaredErrorDerivative;
    } else if (loss == "crossentropy") {
        loss_ = crossEntropy;
        lossDerivative_ = crossEntropyDerivative;
    }
    
    LOG_INFO("Loss function set to: " + loss);
}

bool NeuralNetwork::saveModel(const std::string& modelPath) {
    LOG_INFO("Saving Neural Network to: " + modelPath);
    
    std::ofstream file(modelPath);
    if (!file.is_open()) {
        LOG_ERROR("Failed to open model file for writing");
        return false;
    }
    
    file << layers_.size() << "\n";
    for (const auto& layer : layers_) {
        file << layer.weights.size() << "\n";
        if (!layer.weights.empty()) {
            file << layer.weights[0].size() << "\n";
            for (const auto& row : layer.weights) {
                for (double weight : row) {
                    file << weight << " ";
                }
                file << "\n";
            }
            for (double bias : layer.biases) {
                file << bias << " ";
            }
            file << "\n";
        }
    }
    
    file.close();
    LOG_INFO("Neural Network saved successfully");
    return true;
}

bool NeuralNetwork::loadModel(const std::string& modelPath) {
    LOG_INFO("Loading Neural Network from: " + modelPath);
    
    std::ifstream file(modelPath);
    if (!file.is_open()) {
        LOG_ERROR("Failed to open model file for reading");
        return false;
    }
    
    size_t numLayers;
    file >> numLayers;
    
    layers_.clear();
    for (size_t i = 0; i < numLayers; ++i) {
        Layer layer;
        size_t rows, cols;
        file >> rows >> cols;
        
        layer.weights.resize(rows, std::vector<double>(cols));
        for (size_t j = 0; j < rows; ++j) {
            for (size_t k = 0; k < cols; ++k) {
                file >> layer.weights[j][k];
            }
        }
        
        layer.biases.resize(cols);
        for (size_t k = 0; k < cols; ++k) {
            file >> layer.biases[k];
        }
        
        layers_.push_back(layer);
    }
    
    file.close();
    LOG_INFO("Neural Network loaded successfully");
    return true;
}

void NeuralNetwork::forwardPropagate(const std::vector<double>& input) {
    // Set input layer activations
    layers_[0].activations = input;
    
    // Forward pass through each layer
    for (size_t i = 1; i < layers_.size(); ++i) {
        const auto& prevLayer = layers_[i - 1];
        auto& currentLayer = layers_[i];
        
        currentLayer.activations.resize(currentLayer.biases.size());
        
        for (size_t j = 0; j < currentLayer.biases.size(); ++j) {
            double sum = currentLayer.biases[j];
            for (size_t k = 0; k < prevLayer.activations.size(); ++k) {
                sum += prevLayer.weights[k][j] * prevLayer.activations[k];
            }
            currentLayer.activations[j] = activation_(sum);
        }
    }
}

void NeuralNetwork::backpropagate(const std::vector<double>& target, 
                                  double learningRate) {
    // Calculate output layer gradients
    auto& outputLayer = layers_.back();
    outputLayer.gradients.resize(outputLayer.activations.size());
    
    for (size_t i = 0; i < outputLayer.activations.size(); ++i) {
        double error = target[i] - outputLayer.activations[i];
        outputLayer.gradients[i] = error * activationDerivative_(outputLayer.activations[i]);
    }
    
    // Backpropagate through hidden layers
    for (int i = layers_.size() - 2; i >= 0; --i) {
        auto& currentLayer = layers_[i];
        const auto& nextLayer = layers_[i + 1];
        
        currentLayer.gradients.resize(currentLayer.activations.size());
        
        for (size_t j = 0; j < currentLayer.activations.size(); ++j) {
            double sum = 0.0;
            for (size_t k = 0; k < nextLayer.gradients.size(); ++k) {
                sum += nextLayer.gradients[k] * currentLayer.weights[j][k];
            }
            currentLayer.gradients[j] = sum * activationDerivative_(currentLayer.activations[j]);
        }
    }
    
    // Update weights
    updateWeights(learningRate);
}

void NeuralNetwork::updateWeights(double learningRate) {
    for (size_t i = 0; i < layers_.size() - 1; ++i) {
        auto& currentLayer = layers_[i];
        const auto& nextLayer = layers_[i + 1];
        
        for (size_t j = 0; j < currentLayer.weights.size(); ++j) {
            for (size_t k = 0; k < currentLayer.weights[j].size(); ++k) {
                currentLayer.weights[j][k] += learningRate * 
                    nextLayer.gradients[k] * currentLayer.activations[j];
            }
        }
        
        for (size_t k = 0; k < nextLayer.biases.size(); ++k) {
            nextLayer.biases[k] += learningRate * nextLayer.gradients[k];
        }
    }
}

double NeuralNetwork::relu(double x) {
    return std::max(0.0, x);
}

double NeuralNetwork::reluDerivative(double x) {
    return x > 0 ? 1.0 : 0.0;
}

double NeuralNetwork::sigmoid(double x) {
    return 1.0 / (1.0 + std::exp(-x));
}

double NeuralNetwork::sigmoidDerivative(double x) {
    double s = sigmoid(x);
    return s * (1.0 - s);
}

double NeuralNetwork::tanhActivation(double x) {
    return std::tanh(x);
}

double NeuralNetwork::tanhDerivative(double x) {
    double t = std::tanh(x);
    return 1.0 - t * t;
}

double NeuralNetwork::meanSquaredError(double predicted, double target) {
    return 0.5 * (predicted - target) * (predicted - target);
}

double NeuralNetwork::meanSquaredErrorDerivative(double predicted, double target) {
    return predicted - target;
}

double NeuralNetwork::crossEntropy(double predicted, double target) {
    return -(target * std::log(predicted + 1e-10) + (1 - target) * std::log(1 - predicted + 1e-10));
}

double NeuralNetwork::crossEntropyDerivative(double predicted, double target) {
    return (predicted - target) / (predicted * (1 - predicted) + 1e-10);
}

} // namespace MLModels
} // namespace ConsumerAI
