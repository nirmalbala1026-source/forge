#include "ml_models/XGBoostWrapper.h"
#include "utils/Logger.h"
#include <xgboost/c_api.h>
#include <cstring>
#include <algorithm>
#include <sstream>
#include <iomanip>
#include <stdexcept>

namespace ConsumerAI {
namespace ML {

// ═════════════════════════════════════════════════════════════════════════════
// XGBParams Implementation
// ═════════════════════════════════════════════════════════════════════════════

std::vector<std::pair<std::string, std::string>> XGBParams::toXGBoostFormat() const {
    std::vector<std::pair<std::string, std::string>> params;
    
    // Booster objective and eval_metric
    params.push_back({"booster", "gbtree"});
    params.push_back({"objective", "binary:logistic"});
    params.push_back({"eval_metric", eval_metric});
    
    // Tree-specific parameters
    params.push_back({"max_depth", std::to_string(max_depth)});
    params.push_back({"eta", std::to_string(eta)});
    params.push_back({"subsample", std::to_string(subsample)});
    params.push_back({"colsample_bytree", std::to_string(colsample_bytree)});
    params.push_back({"min_child_weight", std::to_string(min_child_weight)});
    
    // Regularization parameters
    params.push_back({"lambda", std::to_string(lambda)});
    params.push_back({"alpha", std::to_string(alpha)});
    
    // Misc
    params.push_back({"seed", std::to_string(seed)});
    
    return params;
}

// ═════════════════════════════════════════════════════════════════════════════
// XGBoostWrapper Implementation
// ═════════════════════════════════════════════════════════════════════════════

XGBoostWrapper::XGBoostWrapper() {
    LOG_INFO("XGBoostWrapper initialized");
}

XGBoostWrapper::~XGBoostWrapper() {
    freeDMatrix();
    if (booster_ != nullptr) {
        int ret = XGBoosterFree(static_cast<BoosterHandle>(booster_));
        if (ret != 0) {
            LOG_WARN("Failed to free XGBooster handle: " + getXGBoostErrorMessage());
        }
        booster_ = nullptr;
    }
}

XGBoostWrapper::XGBoostWrapper(XGBoostWrapper&& other) noexcept
    : dmatrix_(other.dmatrix_),
      booster_(other.booster_),
      num_features_(other.num_features_),
      feature_names_(std::move(other.feature_names_)),
      training_stats_(std::move(other.training_stats_)) {
    other.dmatrix_ = nullptr;
    other.booster_ = nullptr;
    other.num_features_ = -1;
}

XGBoostWrapper& XGBoostWrapper::operator=(XGBoostWrapper&& other) noexcept {
    if (this != &other) {
        freeDMatrix();
        if (booster_ != nullptr) {
            XGBoosterFree(static_cast<BoosterHandle>(booster_));
        }
        
        dmatrix_ = other.dmatrix_;
        booster_ = other.booster_;
        num_features_ = other.num_features_;
        feature_names_ = std::move(other.feature_names_);
        training_stats_ = std::move(other.training_stats_);
        
        other.dmatrix_ = nullptr;
        other.booster_ = nullptr;
        other.num_features_ = -1;
    }
    return *this;
}

bool XGBoostWrapper::train(const Eigen::MatrixXd& X_train,
                           const Eigen::VectorXd& y_train,
                           const XGBParams& params) {
    
    LOG_INFO("Starting XGBoost training: " + std::to_string(X_train.rows()) + 
             " samples, " + std::to_string(X_train.cols()) + " features");

    if (X_train.rows() != y_train.size()) {
        LOG_ERROR("Mismatch: X_train rows (" + std::to_string(X_train.rows()) + 
                  ") != y_train size (" + std::to_string(y_train.size()) + ")");
        return false;
    }

    if (X_train.cols() == 0) {
        LOG_ERROR("Cannot train with 0 features");
        return false;
    }

    num_features_ = X_train.cols();
    training_stats_.clear();

    // Generate default feature names if not already set
    if (feature_names_.empty()) {
        feature_names_.clear();
        for (int i = 0; i < num_features_; ++i) {
            feature_names_.push_back("feature_" + std::to_string(i));
        }
    }

    try {
        // Create DMatrix from training data
        dmatrix_ = createDMatrix(X_train, &y_train);

        // Create booster
        DMatrixHandle dmats[1] = {static_cast<DMatrixHandle>(dmatrix_)};
        BoosterHandle booster_handle = nullptr;
        
        int ret = XGBoosterCreate(dmats, 1, &booster_handle);
        checkXGBoostError(ret, "XGBoosterCreate");
        booster_ = static_cast<void*>(booster_handle);

        // Set parameters
        auto xgb_params = params.toXGBoostFormat();
        for (const auto& [param_name, param_value] : xgb_params) {
            ret = XGBoosterSetParam(booster_handle, param_name.c_str(), param_value.c_str());
            checkXGBoostError(ret, "XGBoosterSetParam: " + param_name);
        }

        LOG_INFO("Starting boosting rounds (" + std::to_string(params.num_rounds) + " rounds)");

        // Training loop
        for (int round = 0; round < params.num_rounds; ++round) {
            ret = XGBoosterUpdateOneIter(booster_handle, round, booster_handle, dmats[0]);
            checkXGBoostError(ret, "XGBoosterUpdateOneIter");

            // Get eval results periodically
            if ((round + 1) % params.verbose_eval == 0) {
                const char* result_str = nullptr;
                ret = XGBoosterEvalOneIter(booster_handle, round, dmats, 1, &result_str);
                checkXGBoostError(ret, "XGBoosterEvalOneIter");
                
                if (result_str != nullptr) {
                    LOG_INFO("Round " + std::to_string(round + 1) + ": " + std::string(result_str));
                    
                    // Parse metric (format: "train-auc:0.95")
                    std::string result(result_str);
                    size_t colon_pos = result.find(':');
                    if (colon_pos != std::string::npos) {
                        try {
                            double metric_value = std::stod(result.substr(colon_pos + 1));
                            training_stats_[params.eval_metric] = metric_value;
                        } catch (...) {
                            // Ignore parsing errors
                        }
                    }
                }
            }
        }

        LOG_INFO("XGBoost training completed successfully");
        return true;

    } catch (const std::exception& e) {
        LOG_ERROR("XGBoost training failed: " + std::string(e.what()));
        freeDMatrix();
        if (booster_ != nullptr) {
            XGBoosterFree(static_cast<BoosterHandle>(booster_));
            booster_ = nullptr;
        }
        return false;
    }
}

std::vector<float> XGBoostWrapper::predict(const Eigen::MatrixXd& X_test) {
    
    if (booster_ == nullptr) {
        throw std::runtime_error("Model not trained or loaded");
    }

    if (X_test.cols() != num_features_) {
        throw std::invalid_argument(
            "Feature dimension mismatch: expected " + std::to_string(num_features_) +
            ", got " + std::to_string(X_test.cols()));
    }

    LOG_INFO("Making predictions on " + std::to_string(X_test.rows()) + " samples");

    try {
        // Create test DMatrix
        auto test_dmatrix = createDMatrix(X_test, nullptr);

        // Make predictions
        uint32_t out_len = 0;
        const float* out_result = nullptr;

        int ret = XGBoosterPredict(
            static_cast<BoosterHandle>(booster_),
            static_cast<DMatrixHandle>(test_dmatrix),
            0,  // ntree_limit (0 = use all)
            0,  // pred_leaf (0 = prediction, 1 = leaf index)
            0,  // training (0 = test mode)
            &out_len,
            &out_result);
        
        checkXGBoostError(ret, "XGBoosterPredict");

        // Copy predictions to vector
        std::vector<float> predictions(out_result, out_result + out_len);

        // Free test DMatrix
        ret = XGDMatrixFree(static_cast<DMatrixHandle>(test_dmatrix));
        if (ret != 0) {
            LOG_WARN("Failed to free test DMatrix: " + getXGBoostErrorMessage());
        }

        LOG_INFO("Predictions complete: " + std::to_string(predictions.size()) + " values");
        return predictions;

    } catch (const std::exception& e) {
        LOG_ERROR("Prediction failed: " + std::string(e.what()));
        throw;
    }
}

std::unordered_map<std::string, float> XGBoostWrapper::featureImportance() {
    
    if (booster_ == nullptr) {
        throw std::runtime_error("Model not trained or loaded");
    }

    LOG_INFO("Extracting feature importance");

    std::unordered_map<std::string, float> importance_map;

    try {
        // Get feature importance as JSON string
        const char* json_str = nullptr;
        int ret = XGBoosterGetAttr(static_cast<BoosterHandle>(booster_),
                                  "feature_names", &json_str);
        
        if (ret == 0 && json_str != nullptr) {
            LOG_INFO("Retrieved feature_names attribute");
        }

        // Get importance scores
        json_str = nullptr;
        ret = XGBoosterGetAttr(static_cast<BoosterHandle>(booster_),
                              "feature_importance", &json_str);
        
        if (ret == 0 && json_str != nullptr) {
            // Parse JSON-style importance string (format: "feature_0:10.5 feature_1:20.3 ...")
            std::string importance_str(json_str);
            std::istringstream iss(importance_str);
            std::string token;
            
            while (std::getline(iss, token, ' ')) {
                if (token.empty()) continue;
                
                size_t colon_pos = token.find(':');
                if (colon_pos != std::string::npos) {
                    std::string feature = token.substr(0, colon_pos);
                    try {
                        float score = std::stof(token.substr(colon_pos + 1));
                        
                        // Map feature index to name if available
                        size_t idx = std::stoul(feature.substr(8));  // Remove "feature_" prefix
                        if (idx < feature_names_.size()) {
                            importance_map[feature_names_[idx]] = score;
                        } else {
                            importance_map[feature] = score;
                        }
                    } catch (...) {
                        LOG_WARN("Failed to parse importance score: " + token);
                    }
                }
            }
        } else {
            LOG_WARN("Could not retrieve feature importance from model");
        }

        // If no importance scores found, try alternate method via model dump
        if (importance_map.empty()) {
            LOG_INFO("Using alternate method for feature importance extraction");
            
            json_str = nullptr;
            ret = XGBoosterGetAttr(static_cast<BoosterHandle>(booster_),
                                  "dumped_trees", &json_str);
            
            if (ret == 0 && json_str != nullptr) {
                // Parse tree dump and extract feature usage counts
                std::string tree_dump(json_str);
                std::unordered_map<std::string, float> feature_counts;
                
                // Very simple heuristic: count occurrences of each feature in tree dump
                for (int i = 0; i < num_features_; ++i) {
                    std::string feature_field = "f" + std::to_string(i);
                    size_t count = 0;
                    size_t pos = 0;
                    while ((pos = tree_dump.find(feature_field, pos)) != std::string::npos) {
                        count++;
                        pos += feature_field.length();
                    }
                    if (count > 0) {
                        if (i < (int)feature_names_.size()) {
                            importance_map[feature_names_[i]] = static_cast<float>(count);
                        } else {
                            importance_map["feature_" + std::to_string(i)] = static_cast<float>(count);
                        }
                    }
                }
            }
        }

        LOG_INFO("Extracted importance for " + std::to_string(importance_map.size()) + " features");
        return importance_map;

    } catch (const std::exception& e) {
        LOG_ERROR("Feature importance extraction failed: " + std::string(e.what()));
        throw;
    }
}

bool XGBoostWrapper::saveModel(const std::string& filepath) {
    
    if (filepath.empty()) {
        throw std::invalid_argument("Filepath cannot be empty");
    }

    if (booster_ == nullptr) {
        LOG_ERROR("Cannot save: model not trained or loaded");
        return false;
    }

    LOG_INFO("Saving model to: " + filepath);

    try {
        int ret = XGBoosterSaveModel(static_cast<BoosterHandle>(booster_), filepath.c_str());
        checkXGBoostError(ret, "XGBoosterSaveModel: " + filepath);
        
        LOG_INFO("Model saved successfully");
        return true;

    } catch (const std::exception& e) {
        LOG_ERROR("Save failed: " + std::string(e.what()));
        return false;
    }
}

bool XGBoostWrapper::loadModel(const std::string& filepath) {
    
    if (filepath.empty()) {
        throw std::invalid_argument("Filepath cannot be empty");
    }

    LOG_INFO("Loading model from: " + filepath);

    try {
        // Free existing resources
        freeDMatrix();
        if (booster_ != nullptr) {
            XGBoosterFree(static_cast<BoosterHandle>(booster_));
            booster_ = nullptr;
        }

        // Create new booster
        BoosterHandle booster_handle = nullptr;
        int ret = XGBoosterCreate(nullptr, 0, &booster_handle);
        checkXGBoostError(ret, "XGBoosterCreate");
        
        booster_ = static_cast<void*>(booster_handle);

        // Load model
        ret = XGBoosterLoadModel(booster_handle, filepath.c_str());
        checkXGBoostError(ret, "XGBoosterLoadModel: " + filepath);

        LOG_INFO("Model loaded successfully");
        return true;

    } catch (const std::exception& e) {
        LOG_ERROR("Load failed: " + std::string(e.what()));
        if (booster_ != nullptr) {
            XGBoosterFree(static_cast<BoosterHandle>(booster_));
            booster_ = nullptr;
        }
        return false;
    }
}

void XGBoostWrapper::setFeatureNames(const std::vector<std::string>& names) {
    
    if (!names.empty()) {
        if ((int)names.size() != num_features_ && num_features_ != -1) {
            LOG_WARN("Feature names size (" + std::to_string(names.size()) +
                    ") does not match num_features (" + std::to_string(num_features_) + ")");
        }
        feature_names_ = names;
        LOG_INFO("Set " + std::to_string(feature_names_.size()) + " feature names");
    }
}

// ═════════════════════════════════════════════════════════════════════════════
// Private Helper Methods
// ═════════════════════════════════════════════════════════════════════════════

void* XGBoostWrapper::createDMatrix(const Eigen::MatrixXd& X,
                                    const Eigen::VectorXd* y) {
    
    uint32_t num_row = X.rows();
    uint32_t num_col = X.cols();

    if (num_row == 0 || num_col == 0) {
        throw std::invalid_argument("Empty matrix provided");
    }

    // Convert Eigen matrix to float array (row-major)
    auto data = eigenToFloatArray(X);

    // Create DMatrix
    DMatrixHandle dmatrix = nullptr;
    int ret = XGDMatrixCreateFromMat(
        data.data(),           // data pointer
        num_row,               // number of rows
        num_col,               // number of columns
        -1.0f,                 // missing value (default)
        &dmatrix);
    
    checkXGBoostError(ret, "XGDMatrixCreateFromMat");

    // Set labels if provided
    if (y != nullptr && y->size() == (int)num_row) {
        auto y_float = eigenToFloatArray(y->transpose().matrix());
        ret = XGDMatrixSetFloatInfo(dmatrix, "label", y_float.data(), num_row);
        checkXGBoostError(ret, "XGDMatrixSetFloatInfo");
    }

    return static_cast<void*>(dmatrix);
}

void XGBoostWrapper::freeDMatrix() {
    
    if (dmatrix_ != nullptr) {
        int ret = XGDMatrixFree(static_cast<DMatrixHandle>(dmatrix_));
        if (ret != 0) {
            LOG_WARN("Failed to free DMatrix: " + getXGBoostErrorMessage());
        }
        dmatrix_ = nullptr;
    }
}

void XGBoostWrapper::checkXGBoostError(int ret, const std::string& operation) {
    
    if (ret != 0) {
        std::string error_msg = "XGBoost error in " + operation + ": " + 
                               getXGBoostErrorMessage();
        throw std::runtime_error(error_msg);
    }
}

std::vector<float> XGBoostWrapper::eigenToFloatArray(const Eigen::MatrixXd& X) {
    
    std::vector<float> result;
    result.reserve(X.size());

    // Convert to row-major order (XGBoost expects C-style row-major)
    for (int i = 0; i < X.rows(); ++i) {
        for (int j = 0; j < X.cols(); ++j) {
            result.push_back(static_cast<float>(X(i, j)));
        }
    }

    return result;
}

std::string XGBoostWrapper::getXGBoostErrorMessage() {
    
    const char* error_str = XGBGetLastError();
    if (error_str != nullptr) {
        return std::string(error_str);
    }
    return "Unknown error";
}

} // namespace ML
} // namespace ConsumerAI
