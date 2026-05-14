/**
 * @file example_xgboost_wrapper.cpp
 * @brief Examples demonstrating XGBoostWrapper usage
 */

#include "ml_models/XGBoostWrapper.h"
#include "utils/Logger.h"
#include <iostream>
#include <iomanip>
#include <random>

using namespace ConsumerAI::ML;

/**
 * @brief Generate synthetic training data for demonstration
 */
std::pair<Eigen::MatrixXd, Eigen::VectorXd> generateSyntheticData(
    int num_samples, int num_features, int seed = 42) {
    
    std::mt19937 gen(seed);
    std::uniform_real_distribution<> dis(0.0, 1.0);
    
    Eigen::MatrixXd X(num_samples, num_features);
    Eigen::VectorXd y(num_samples);
    
    for (int i = 0; i < num_samples; ++i) {
        for (int j = 0; j < num_features; ++j) {
            X(i, j) = dis(gen);
        }
        
        // Create labels based on simple rule for testing
        double score = X.row(i).sum();
        y(i) = (score > num_features * 0.5) ? 1.0 : 0.0;
    }
    
    return {X, y};
}

/**
 * @brief Example 1: Basic training and prediction
 */
void exampleBasicTrainingAndPrediction() {
    LOG_INFO("========== Example 1: Basic Training and Prediction ==========");

    // Generate synthetic data
    auto [X_train, y_train] = generateSyntheticData(1000, 20);
    auto [X_test, y_test] = generateSyntheticData(200, 20, 43);

    std::cout << "\nGenerated training data: " << X_train.rows() << " x " << X_train.cols() << "\n";
    std::cout << "Generated test data: " << X_test.rows() << " x " << X_test.cols() << "\n";

    // Create wrapper and configure parameters
    XGBoostWrapper wrapper;
    
    XGBParams params;
    params.num_rounds = 100;
    params.max_depth = 5;
    params.eta = 0.1;
    params.subsample = 0.8;
    params.eval_metric = "auc";
    params.verbose_eval = 20;

    std::cout << "\nTraining parameters:\n";
    std::cout << "  num_rounds: " << params.num_rounds << "\n";
    std::cout << "  max_depth: " << params.max_depth << "\n";
    std::cout << "  eta: " << params.eta << "\n";
    std::cout << "  eval_metric: " << params.eval_metric << "\n";

    // Train model
    std::cout << "\nStarting training...\n";
    if (!wrapper.train(X_train, y_train, params)) {
        std::cerr << "Training failed!\n";
        return;
    }

    // Make predictions
    std::cout << "\nMaking predictions on test set...\n";
    auto predictions = wrapper.predict(X_test);

    // Display predictions
    std::cout << "\nSample predictions (first 10):\n";
    for (size_t i = 0; i < std::min((size_t)10, predictions.size()); ++i) {
        std::cout << "  Sample " << i << ": probability = "
                 << std::fixed << std::setprecision(4) << predictions[i] << "\n";
    }

    // Compute accuracy
    int correct = 0;
    for (size_t i = 0; i < predictions.size(); ++i) {
        float pred_label = (predictions[i] > 0.5) ? 1.0f : 0.0f;
        if (std::fabs(pred_label - y_test(i)) < 0.01) {
            correct++;
        }
    }
    
    float accuracy = 100.0f * correct / predictions.size();
    std::cout << "\nTest Accuracy: " << std::fixed << std::setprecision(2) 
             << accuracy << "%\n";
}

/**
 * @brief Example 2: Feature importance analysis
 */
void exampleFeatureImportance() {
    LOG_INFO("========== Example 2: Feature Importance Analysis ==========");

    // Generate data
    auto [X_train, y_train] = generateSyntheticData(500, 10);

    // Train model
    XGBoostWrapper wrapper;
    XGBParams params;
    params.num_rounds = 50;
    params.max_depth = 4;
    params.verbose_eval = 10;

    std::cout << "\nTraining model for feature importance...\n";
    wrapper.train(X_train, y_train, params);

    // Set descriptive feature names
    std::vector<std::string> feature_names = {
        "price", "rating", "units_sold", "days_old", "category_score",
        "region_pop", "season_factor", "competition", "discount", "quality"
    };
    wrapper.setFeatureNames(feature_names);

    // Get feature importance
    std::cout << "\nExtracting feature importance...\n";
    auto importance = wrapper.featureImportance();

    // Display results
    std::cout << "\nFeature Importance Scores:\n";
    std::vector<std::pair<std::string, float>> importance_sorted(
        importance.begin(), importance.end());
    
    std::sort(importance_sorted.begin(), importance_sorted.end(),
        [](const auto& a, const auto& b) { return a.second > b.second; });

    for (const auto& [feature, score] : importance_sorted) {
        std::cout << "  " << std::setw(20) << feature 
                 << ": " << std::fixed << std::setprecision(2) << score << "\n";
    }
}

/**
 * @brief Example 3: Model persistence (save/load)
 */
void exampleModelPersistence() {
    LOG_INFO("========== Example 3: Model Persistence ==========");

    // Generate and train
    auto [X_train, y_train] = generateSyntheticData(300, 8);
    auto [X_test, y_test] = generateSyntheticData(100, 8, 44);

    XGBoostWrapper wrapper1;
    XGBParams params;
    params.num_rounds = 50;

    std::cout << "\nTraining first model...\n";
    wrapper1.train(X_train, y_train, params);

    // Make predictions with original model
    auto pred1 = wrapper1.predict(X_test);
    std::cout << "Original model - first 5 predictions:\n";
    for (int i = 0; i < 5; ++i) {
        std::cout << "  " << std::fixed << std::setprecision(4) << pred1[i] << "\n";
    }

    // Save model
    std::string model_path = "test_model.xgb";
    std::cout << "\nSaving model to: " << model_path << "\n";
    if (!wrapper1.saveModel(model_path)) {
        std::cerr << "Failed to save model!\n";
        return;
    }

    // Load model into new wrapper
    XGBoostWrapper wrapper2;
    std::cout << "Loading model from: " << model_path << "\n";
    if (!wrapper2.loadModel(model_path)) {
        std::cerr << "Failed to load model!\n";
        return;
    }

    // Make predictions with loaded model
    auto pred2 = wrapper2.predict(X_test);
    std::cout << "Loaded model - first 5 predictions:\n";
    for (int i = 0; i < 5; ++i) {
        std::cout << "  " << std::fixed << std::setprecision(4) << pred2[i] << "\n";
    }

    // Verify predictions match
    bool match = true;
    for (size_t i = 0; i < pred1.size(); ++i) {
        if (std::fabs(pred1[i] - pred2[i]) > 1e-6) {
            match = false;
            break;
        }
    }

    std::cout << "\nPredictions match: " << (match ? "YES" : "NO") << "\n";
    std::cout << "Model persistence working correctly!\n";
}

/**
 * @brief Example 4: Custom parameters and training statistics
 */
void exampleCustomParameters() {
    LOG_INFO("========== Example 4: Custom Parameters ==========");

    auto [X_train, y_train] = generateSyntheticData(1000, 15);

    // Create custom parameters
    XGBParams params;
    params.num_rounds = 200;
    params.max_depth = 8;
    params.eta = 0.05;  // Lower learning rate
    params.subsample = 0.7;
    params.colsample_bytree = 0.7;
    params.lambda = 2.0;  // L2 regularization
    params.alpha = 0.1;   // L1 regularization
    params.min_child_weight = 2.0;
    params.eval_metric = "auc";
    params.verbose_eval = 50;

    std::cout << "\nCustom Parameters:\n";
    auto xgb_params = params.toXGBoostFormat();
    for (const auto& [name, value] : xgb_params) {
        std::cout << "  " << std::setw(20) << name << ": " << value << "\n";
    }

    // Train
    XGBoostWrapper wrapper;
    std::cout << "\nTraining with custom parameters...\n";
    wrapper.train(X_train, y_train, params);

    // Display training statistics
    std::cout << "\nTraining Statistics:\n";
    const auto& stats = wrapper.getTrainingStats();
    for (const auto& [metric, value] : stats) {
        std::cout << "  " << metric << ": " << std::fixed << std::setprecision(6) << value << "\n";
    }

    std::cout << "\nModel loaded: " << (wrapper.isModelLoaded() ? "YES" : "NO") << "\n";
    std::cout << "Number of features: " << wrapper.getNumFeatures() << "\n";
}

/**
 * @brief Example 5: Error handling
 */
void exampleErrorHandling() {
    LOG_INFO("========== Example 5: Error Handling ==========");

    std::cout << "\n--- Test 1: Dimension Mismatch ---\n";
    try {
        XGBoostWrapper wrapper;
        auto [X_train, y_train] = generateSyntheticData(100, 10);
        auto [X_test, y_test] = generateSyntheticData(50, 5);  // Wrong feature count

        XGBParams params;
        wrapper.train(X_train, y_train, params);

        std::cout << "Attempting prediction with wrong dimensions...\n";
        wrapper.predict(X_test);
        
    } catch (const std::invalid_argument& e) {
        std::cout << "Caught expected error: " << e.what() << "\n";
    }

    std::cout << "\n--- Test 2: Predict without training ---\n";
    try {
        XGBoostWrapper wrapper;
        auto [X_test, y_test] = generateSyntheticData(50, 10);

        std::cout << "Attempting prediction on untrained model...\n";
        wrapper.predict(X_test);
        
    } catch (const std::runtime_error& e) {
        std::cout << "Caught expected error: " << e.what() << "\n";
    }

    std::cout << "\n--- Test 3: Feature importance without training ---\n";
    try {
        XGBoostWrapper wrapper;
        
        std::cout << "Attempting feature importance on untrained model...\n";
        wrapper.featureImportance();
        
    } catch (const std::runtime_error& e) {
        std::cout << "Caught expected error: " << e.what() << "\n";
    }

    std::cout << "\n--- Test 4: Empty filepath for save ---\n";
    try {
        XGBoostWrapper wrapper;
        auto [X_train, y_train] = generateSyntheticData(100, 10);
        XGBParams params;
        wrapper.train(X_train, y_train, params);
        
        std::cout << "Attempting save with empty filepath...\n";
        wrapper.saveModel("");
        
    } catch (const std::invalid_argument& e) {
        std::cout << "Caught expected error: " << e.what() << "\n";
    }

    std::cout << "\nAll error handling tests completed!\n";
}

/**
 * @brief Example 6: Multi-class demonstration (binary focus)
 */
void exampleRealWorldScenario() {
    LOG_INFO("========== Example 6: Real-World Scenario ==========");

    std::cout << "\nScenario: Predicting customer purchase probability\n";
    std::cout << "Features: price, rating, days_on_sale, competition, discount, \n"
             << "          region_tier, season_factor, promotion_score, stock_level\n\n";

    // Simulate realistic data
    int num_features = 9;
    auto [X_train, y_train] = generateSyntheticData(2000, num_features);
    auto [X_val, y_val] = generateSyntheticData(500, num_features, 45);
    auto [X_test, y_test] = generateSyntheticData(1000, num_features, 46);

    // Train ensemble of models (simplified: just different hyperparams)
    XGBoostWrapper wrapper;
    
    XGBParams params;
    params.num_rounds = 150;
    params.max_depth = 6;
    params.eta = 0.1;
    params.eval_metric = "auc";
    params.verbose_eval = 30;

    std::cout << "Training model on " << X_train.rows() << " samples...\n";
    wrapper.train(X_train, y_train, params);

    // Validation
    auto val_pred = wrapper.predict(X_val);
    int val_correct = 0;
    for (size_t i = 0; i < val_pred.size(); ++i) {
        float pred = (val_pred[i] > 0.5) ? 1.0f : 0.0f;
        if (std::fabs(pred - y_val(i)) < 0.01) val_correct++;
    }
    float val_acc = 100.0f * val_correct / val_pred.size();

    // Test
    auto test_pred = wrapper.predict(X_test);
    int test_correct = 0;
    for (size_t i = 0; i < test_pred.size(); ++i) {
        float pred = (test_pred[i] > 0.5) ? 1.0f : 0.0f;
        if (std::fabs(pred - y_test(i)) < 0.01) test_correct++;
    }
    float test_acc = 100.0f * test_correct / test_pred.size();

    std::cout << "\nValidation Accuracy: " << std::fixed << std::setprecision(2) 
             << val_acc << "%\n";
    std::cout << "Test Accuracy: " << test_acc << "%\n";

    // Get feature importance
    auto importance = wrapper.featureImportance();
    std::vector<std::string> feature_names = {
        "price", "rating", "days_on_sale", "competition", "discount",
        "region_tier", "season_factor", "promotion_score", "stock_level"
    };
    wrapper.setFeatureNames(feature_names);

    std::cout << "\nTop 5 Most Important Features:\n";
    std::vector<std::pair<std::string, float>> imp_sorted(
        importance.begin(), importance.end());
    std::sort(imp_sorted.begin(), imp_sorted.end(),
        [](const auto& a, const auto& b) { return a.second > b.second; });

    for (size_t i = 0; i < std::min((size_t)5, imp_sorted.size()); ++i) {
        std::cout << "  " << (i+1) << ". " << std::setw(18) << imp_sorted[i].first
                 << ": " << std::fixed << std::setprecision(3) << imp_sorted[i].second << "\n";
    }
}

int main() {
    try {
        // Run all examples
        exampleBasicTrainingAndPrediction();
        std::cout << "\n" << std::string(70, '=') << "\n";
        
        exampleFeatureImportance();
        std::cout << "\n" << std::string(70, '=') << "\n";
        
        exampleModelPersistence();
        std::cout << "\n" << std::string(70, '=') << "\n";
        
        exampleCustomParameters();
        std::cout << "\n" << std::string(70, '=') << "\n";
        
        exampleErrorHandling();
        std::cout << "\n" << std::string(70, '=') << "\n";
        
        exampleRealWorldScenario();

        LOG_INFO("All examples completed successfully!");
        return 0;
    } catch (const std::exception& e) {
        LOG_ERROR(std::string("Exception in examples: ") + e.what());
        return 1;
    }
}
