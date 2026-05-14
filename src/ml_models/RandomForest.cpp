#include "ml_models/RandomForest.h"
#include "utils/Logger.h"
#include <algorithm>
#include <random>
#include <cmath>

namespace ConsumerAI {
namespace MLModels {

RandomForest::RandomForest(int nTrees, int maxDepth) 
    : nTrees_(nTrees), maxDepth_(maxDepth), minSamplesSplit_(2) {
    trees_.resize(nTrees_);
    LOG_INFO("RandomForest initialized with " + std::to_string(nTrees) + " trees");
}

RandomForest::~RandomForest() {
    LOG_INFO("RandomForest destroyed");
}

bool RandomForest::train(const std::vector<ProcessedData>& trainingData,
                         const std::vector<double>& labels) {
    
    LOG_INFO("Training Random Forest with " + std::to_string(trainingData.size()) + " samples");
    
    if (trainingData.empty() || trainingData.size() != labels.size()) {
        LOG_ERROR("Invalid training data");
        return false;
    }
    
    // Convert ProcessedData to feature vectors
    std::vector<std::vector<double>> features;
    for (const auto& data : trainingData) {
        features.push_back(data.features);
    }
    
    // Train each tree
    for (int i = 0; i < nTrees_; ++i) {
        LOG_INFO("Training tree " + std::to_string(i + 1) + "/" + std::to_string(nTrees_));
        
        // Bootstrap sample
        auto indices = bootstrapSample(trainingData.size());
        
        trees_[i].root = buildTree(features, labels, indices, 0);
    }
    
    LOG_INFO("Random Forest training complete");
    return true;
}

double RandomForest::predict(const std::vector<double>& features) {
    if (trees_.empty()) return 0.0;
    
    double sum = 0.0;
    for (const auto& tree : trees_) {
        sum += tree.predict(features);
    }
    
    return sum / trees_.size();
}

std::vector<double> RandomForest::predictBatch(
    const std::vector<std::vector<double>>& features) {
    
    LOG_INFO("Predicting batch of " + std::to_string(features.size()) + " samples");
    
    std::vector<double> predictions;
    for (const auto& feature : features) {
        predictions.push_back(predict(feature));
    }
    
    return predictions;
}

std::vector<double> RandomForest::getFeatureImportance() {
    return featureImportance_;
}

DecisionTree RandomForest::buildTree(const std::vector<std::vector<double>>& features,
                                     const std::vector<double>& labels,
                                     const std::vector<size_t>& indices,
                                     int depth) {
    
    DecisionTree tree;
    
    // Stopping criteria
    if (depth >= maxDepth_ || indices.size() < static_cast<size_t>(minSamplesSplit_)) {
        tree.root = std::make_unique<DecisionTree::Node>();
        tree.root->isLeaf = true;
        
        // Calculate mean of labels as leaf value
        double sum = 0.0;
        for (size_t idx : indices) {
            sum += labels[idx];
        }
        tree.root->value = sum / indices.size();
        
        return tree;
    }
    
    // Find best split
    auto [featureIdx, threshold] = findBestSplit(features, labels, indices);
    
    if (featureIdx == -1) {
        // No good split found, make leaf
        tree.root = std::make_unique<DecisionTree::Node>();
        tree.root->isLeaf = true;
        
        double sum = 0.0;
        for (size_t idx : indices) {
            sum += labels[idx];
        }
        tree.root->value = sum / indices.size();
        
        return tree;
    }
    
    // Create internal node
    tree.root = std::make_unique<DecisionTree::Node>();
    tree.root->featureIndex = featureIdx;
    tree.root->threshold = threshold;
    tree.root->isLeaf = false;
    
    // Split indices
    std::vector<size_t> leftIndices, rightIndices;
    for (size_t idx : indices) {
        if (features[idx][featureIdx] <= threshold) {
            leftIndices.push_back(idx);
        } else {
            rightIndices.push_back(idx);
        }
    }
    
    // Recursively build subtrees
    tree.root->left = std::make_unique<DecisionTree::Node>(
        buildTree(features, labels, leftIndices, depth + 1).root->clone());
    tree.root->right = std::make_unique<DecisionTree::Node>(
        buildTree(features, labels, rightIndices, depth + 1).root->clone());
    
    return tree;
}

std::pair<size_t, double> RandomForest::findBestSplit(
    const std::vector<std::vector<double>>& features,
    const std::vector<double>& labels,
    const std::vector<size_t>& indices) {
    
    double bestGini = std::numeric_limits<double>::max();
    size_t bestFeature = 0;
    double bestThreshold = 0.0;
    
    size_t numFeatures = features[0].size();
    
    for (size_t feat = 0; feat < numFeatures; ++feat) {
        // Get unique values for this feature
        std::vector<double> values;
        for (size_t idx : indices) {
            values.push_back(features[idx][feat]);
        }
        std::sort(values.begin(), values.end());
        values.erase(std::unique(values.begin(), values.end()), values.end());
        
        // Try each threshold
        for (double threshold : values) {
            std::vector<size_t> leftIndices, rightIndices;
            for (size_t idx : indices) {
                if (features[idx][feat] <= threshold) {
                    leftIndices.push_back(idx);
                } else {
                    rightIndices.push_back(idx);
                }
            }
            
            if (leftIndices.empty() || rightIndices.empty()) continue;
            
            // Calculate weighted Gini
            std::vector<double> leftLabels, rightLabels;
            for (size_t idx : leftIndices) leftLabels.push_back(labels[idx]);
            for (size_t idx : rightIndices) rightLabels.push_back(labels[idx]);
            
            double gini = (static_cast<double>(leftIndices.size()) / indices.size()) * 
                          calculateGini(leftLabels) +
                         (static_cast<double>(rightIndices.size()) / indices.size()) * 
                          calculateGini(rightLabels);
            
            if (gini < bestGini) {
                bestGini = gini;
                bestFeature = feat;
                bestThreshold = threshold;
            }
        }
    }
    
    return {bestFeature, bestThreshold};
}

double RandomForest::calculateGini(const std::vector<double>& labels) {
    if (labels.empty()) return 0.0;
    
    // Binary classification: convert to 0/1
    int count1 = 0;
    for (double label : labels) {
        if (label > 0.5) count1++;
    }
    
    double p1 = static_cast<double>(count1) / labels.size();
    double p0 = 1.0 - p1;
    
    return 1.0 - p1 * p1 - p0 * p0;
}

std::vector<size_t> RandomForest::bootstrapSample(size_t nSamples) {
    std::vector<size_t> indices;
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<size_t> dist(0, nSamples - 1);
    
    for (size_t i = 0; i < nSamples; ++i) {
        indices.push_back(dist(gen));
    }
    
    return indices;
}

double DecisionTree::predict(const std::vector<double>& features) {
    if (!root) return 0.0;
    
    const Node* node = root.get();
    while (!node->isLeaf) {
        if (node->featureIndex < features.size()) {
            if (features[node->featureIndex] <= node->threshold) {
                node = node->left.get();
            } else {
                node = node->right.get();
            }
        } else {
            break;
        }
    }
    
    return node->value;
}

} // namespace MLModels
} // namespace ConsumerAI
