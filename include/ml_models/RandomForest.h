#pragma once

#include <string>
#include <vector>
#include <map>
#include <memory>
#include "../preprocessing/DataPreprocessor.h"

namespace ConsumerAI {
namespace MLModels {

struct DecisionTree {
    struct Node {
        int featureIndex;
        double threshold;
        double value;
        bool isLeaf;
        std::unique_ptr<Node> left;
        std::unique_ptr<Node> right;
    };
    
    std::unique_ptr<Node> root;
    double predict(const std::vector<double>& features);
};

class RandomForest {
public:
    RandomForest(int nTrees = 100, int maxDepth = 10);
    ~RandomForest();

    // Training
    bool train(const std::vector<ProcessedData>& trainingData,
              const std::vector<double>& labels);
    
    // Prediction
    double predict(const std::vector<double>& features);
    std::vector<double> predictBatch(
        const std::vector<std::vector<double>>& features);
    
    // Feature importance
    std::vector<double> getFeatureImportance();
    
    // Hyperparameters
    void setNTrees(int nTrees) { nTrees_ = nTrees; }
    void setMaxDepth(int maxDepth) { maxDepth_ = maxDepth; }
    void setMinSamplesSplit(int minSamples) { minSamplesSplit_ = minSamples; }

private:
    int nTrees_;
    int maxDepth_;
    int minSamplesSplit_;
    std::vector<DecisionTree> trees_;
    std::vector<double> featureImportance_;
    
    DecisionTree buildTree(const std::vector<std::vector<double>>& features,
                          const std::vector<double>& labels,
                          const std::vector<size_t>& indices,
                          int depth);
    std::pair<size_t, double> findBestSplit(
        const std::vector<std::vector<double>>& features,
        const std::vector<double>& labels,
        const std::vector<size_t>& indices);
    double calculateGini(const std::vector<double>& labels);
    std::vector<size_t> bootstrapSample(size_t nSamples);
};

} // namespace MLModels
} // namespace ConsumerAI
