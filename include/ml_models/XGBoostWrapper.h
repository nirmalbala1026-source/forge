#pragma once

/**
 * @file XGBoostWrapper.h
 * @brief C++ wrapper for XGBoost C API with Eigen integration.
 *
 * Provides a high-level interface for training binary classifiers, making
 * predictions, and managing models using the XGBoost C API.
 *
 * Requires: xgboost library with C API headers
 */

#include <string>
#include <vector>
#include <unordered_map>
#include <memory>
#include <Eigen/Dense>

namespace ConsumerAI {
namespace ML {

// ═════════════════════════════════════════════════════════════════════════════
// XGBoost Parameters
// ═════════════════════════════════════════════════════════════════════════════

/**
 * @brief Configuration parameters for XGBoost model training.
 */
struct XGBParams {
    // Boosting parameters
    int num_rounds = 200;              // Number of boosting iterations
    int max_depth = 6;                 // Maximum tree depth
    double eta = 0.1;                  // Learning rate
    double subsample = 0.8;            // Subsample ratio of training data
    double colsample_bytree = 0.8;     // Subsample ratio of features per tree
    double lambda = 1.0;               // L2 regularization term on weights
    double alpha = 0.0;                // L1 regularization term on weights
    double min_child_weight = 1.0;     // Minimum sum of instance weight needed in leaf
    
    // Training parameters
    std::string eval_metric = "auc";   // Evaluation metric: auc, logloss, error
    int seed = 42;                     // Random seed
    int verbose_eval = 10;             // Print evaluation metric every N rounds
    bool single_precision = true;      // Use single precision floats (faster)
    
    /**
     * @brief Convert parameters to XGBoost format.
     * @return Vector of (param_name, param_value) strings
     */
    std::vector<std::pair<std::string, std::string>> toXGBoostFormat() const;
};

// ═════════════════════════════════════════════════════════════════════════════
// XGBoost Wrapper Class
// ═════════════════════════════════════════════════════════════════════════════

/**
 * @brief Wrapper for XGBoost C API with Eigen matrix integration.
 *
 * Handles:
 * - Model training with binary classification
 * - Prediction on new data
 * - Model serialization (save/load)
 * - Feature importance extraction
 * - Automatic memory management of XGBoost objects
 * - Error handling with return code checking
 */
class XGBoostWrapper {
public:
    XGBoostWrapper();
    ~XGBoostWrapper();

    // Delete copy operations (manage XGBoost object lifecycle)
    XGBoostWrapper(const XGBoostWrapper&) = delete;
    XGBoostWrapper& operator=(const XGBoostWrapper&) = delete;

    // Allow move operations
    XGBoostWrapper(XGBoostWrapper&&) noexcept;
    XGBoostWrapper& operator=(XGBoostWrapper&&) noexcept;

    /**
     * @brief Train a binary classification model.
     *
     * @param X_train Features matrix (rows=samples, cols=features)
     * @param y_train Binary labels (0 or 1)
     * @param params Training parameters
     * @return true if training successful, false otherwise
     *
     * @throws std::runtime_error if XGBoost C API call fails
     *
     * @example
     * Eigen::MatrixXd X_train(100, 20);  // 100 samples, 20 features
     * Eigen::VectorXd y_train(100);      // 100 labels (0/1)
     * XGBParams params;
     * params.num_rounds = 200;
     * params.max_depth = 6;
     * wrapper.train(X_train, y_train, params);
     */
    bool train(const Eigen::MatrixXd& X_train,
               const Eigen::VectorXd& y_train,
               const XGBParams& params);

    /**
     * @brief Make predictions on new data.
     *
     * @param X_test Feature matrix (rows=samples, cols=features)
     * @return Vector of prediction probabilities [0, 1]
     *
     * @throws std::runtime_error if model not trained or prediction fails
     * @throws std::invalid_argument if feature dimension mismatch
     *
     * @example
     * Eigen::MatrixXd X_test(50, 20);  // Must have 20 features
     * auto predictions = wrapper.predict(X_test);
     * for (float prob : predictions) {
     *     std::cout << "Purchase probability: " << prob << "\n";
     * }
     */
    std::vector<float> predict(const Eigen::MatrixXd& X_test);

    /**
     * @brief Get feature importance (gain-based).
     *
     * @return Map of feature_name -> importance_score
     *
     * @throws std::runtime_error if model not trained
     *
     * Gain importance measures the improvement in prediction from using a feature.
     * Higher values = more important features.
     *
     * @example
     * auto importance = wrapper.featureImportance();
     * for (const auto& [feature, score] : importance) {
     *     std::cout << feature << ": " << score << "\n";
     * }
     */
    std::unordered_map<std::string, float> featureImportance();

    /**
     * @brief Save trained model to file.
     *
     * @param filepath Path where model will be saved
     * @return true if successful, false otherwise
     *
     * @throws std::runtime_error if save fails
     * @throws std::invalid_argument if filepath is empty
     *
     * Uses XGBoost's native binary format (.model or .xgb extension recommended).
     * Can be loaded with loadModel().
     */
    bool saveModel(const std::string& filepath);

    /**
     * @brief Load trained model from file.
     *
     * @param filepath Path to saved model file
     * @return true if successful, false otherwise
     *
     * @throws std::runtime_error if load fails
     * @throws std::invalid_argument if file not found
     */
    bool loadModel(const std::string& filepath);

    /**
     * @brief Check if model has been trained/loaded.
     * @return true if model is ready for prediction
     */
    bool isModelLoaded() const { return booster_ != nullptr; }

    /**
     * @brief Get number of features used in training.
     * @return Number of features, or -1 if model not trained
     */
    int getNumFeatures() const { return num_features_; }

    /**
     * @brief Get feature names for interpretability.
     * @return Vector of feature names (auto-generated if not provided)
     */
    const std::vector<std::string>& getFeatureNames() const {
        return feature_names_;
    }

    /**
     * @brief Set feature names for better interpretability.
     * @param names Vector of feature names (size must match training features)
     */
    void setFeatureNames(const std::vector<std::string>& names);

    /**
     * @brief Get training statistics.
     * @return Map of metric_name -> final_value
     */
    const std::unordered_map<std::string, double>& getTrainingStats() const {
        return training_stats_;
    }

private:
    // XGBoost handles (opaque pointers from C API)
    void* dmatrix_ = nullptr;              // XGDMatrix (training data)
    void* booster_ = nullptr;              // XGBoosterHandle (model)
    
    // Metadata
    int num_features_ = -1;                 // Number of features
    std::vector<std::string> feature_names_; // Feature names for interpretability
    std::unordered_map<std::string, double> training_stats_;  // Training metrics

    // ── XGBoost C API wrappers ───────────────────────────────────────────────

    /**
     * @brief Create DMatrix from Eigen matrix.
     *
     * @param X Eigen matrix (rows=samples, cols=features)
     * @param y Optional labels
     * @return XGDMatrix handle
     *
     * @throws std::runtime_error if matrix creation fails
     */
    void* createDMatrix(const Eigen::MatrixXd& X,
                        const Eigen::VectorXd* y = nullptr);

    /**
     * @brief Free DMatrix resources.
     */
    void freeDMatrix();

    /**
     * @brief Check XGBoost return code and throw on error.
     *
     * @param ret Return code from XGBoost C API
     * @param operation Name of operation for error message
     *
     * @throws std::runtime_error if ret != 0
     */
    static void checkXGBoostError(int ret, const std::string& operation);

    /**
     * @brief Convert Eigen matrix to C-style array (row-major).
     *
     * @param X Eigen matrix
     * @return Vector of float values (row-major order)
     */
    static std::vector<float> eigenToFloatArray(const Eigen::MatrixXd& X);

    /**
     * @brief Get last XGBoost error message.
     * @return Error message string
     */
    static std::string getXGBoostErrorMessage();
};

} // namespace ML
} // namespace ConsumerAI
