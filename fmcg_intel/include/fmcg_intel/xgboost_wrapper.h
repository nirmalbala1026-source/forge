#pragma once

#include <Eigen/Dense>

#include <map>
#include <string>
#include <vector>

namespace fmcg {

struct XGBParams {
    int num_rounds = 200;
    int max_depth = 6;
    double eta = 0.1;
    double subsample = 0.8;
    std::string eval_metric = "auc";
    std::vector<std::string> feature_names;
};

class XGBoostWrapper {
public:
    XGBoostWrapper() = default;
    ~XGBoostWrapper();

    XGBoostWrapper(const XGBoostWrapper&) = delete;
    XGBoostWrapper& operator=(const XGBoostWrapper&) = delete;

    XGBoostWrapper(XGBoostWrapper&& other) noexcept;
    XGBoostWrapper& operator=(XGBoostWrapper&& other) noexcept;

    void train(const Eigen::MatrixXd& X_train,
               const Eigen::VectorXd& y_train,
               const XGBParams& params = XGBParams{});

    std::vector<float> predict(const Eigen::MatrixXd& X_test) const;

    void saveModel(const std::string& path) const;
    void loadModel(const std::string& path);

    std::map<std::string, float> featureImportance() const;

private:
    void* booster_ = nullptr; // BoosterHandle from xgboost/c_api.h
    std::vector<std::string> feature_names_;

    void free_booster() noexcept;
    void ensure_trained(const char* operation) const;
};

} // namespace fmcg
