#include "fmcg_intel/xgboost_wrapper.h"

#include <xgboost/c_api.h>

#include <cstddef>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace fmcg {
namespace {

void check_xgb(int rc, const char* operation) {
    if (rc != 0) {
        const char* last_error = XGBGetLastError();
        std::ostringstream oss;
        oss << "XGBoostWrapper: " << operation << " failed";
        if (last_error && *last_error) {
            oss << ": " << last_error;
        }
        throw std::runtime_error(oss.str());
    }
}

std::string as_param(int value) {
    return std::to_string(value);
}

std::string as_param(double value) {
    std::ostringstream oss;
    oss << value;
    return oss.str();
}

std::vector<float> to_row_major_float(const Eigen::MatrixXd& matrix) {
    std::vector<float> values;
    values.reserve(static_cast<std::size_t>(matrix.rows() * matrix.cols()));

    for (Eigen::Index row = 0; row < matrix.rows(); ++row) {
        for (Eigen::Index col = 0; col < matrix.cols(); ++col) {
            values.push_back(static_cast<float>(matrix(row, col)));
        }
    }

    return values;
}

std::vector<std::string> default_feature_names(Eigen::Index cols) {
    std::vector<std::string> names;
    names.reserve(static_cast<std::size_t>(cols));
    for (Eigen::Index col = 0; col < cols; ++col) {
        names.push_back("f" + std::to_string(col));
    }
    return names;
}

void set_feature_names(DMatrixHandle matrix, const std::vector<std::string>& names) {
    if (names.empty()) {
        return;
    }

    std::vector<const char*> raw_names;
    raw_names.reserve(names.size());
    for (const auto& name : names) {
        raw_names.push_back(name.c_str());
    }

    check_xgb(
        XGDMatrixSetStrFeatureInfo(
            matrix,
            "feature_name",
            raw_names.data(),
            static_cast<bst_ulong>(raw_names.size())),
        "set DMatrix feature names");
}

void set_booster_feature_names(BoosterHandle booster, const std::vector<std::string>& names) {
    if (names.empty()) {
        return;
    }

    std::vector<const char*> raw_names;
    raw_names.reserve(names.size());
    for (const auto& name : names) {
        raw_names.push_back(name.c_str());
    }

    check_xgb(
        XGBoosterSetStrFeatureInfo(
            booster,
            "feature_name",
            raw_names.data(),
            static_cast<bst_ulong>(raw_names.size())),
        "set booster feature names");
}

std::vector<std::string> get_booster_feature_names(BoosterHandle booster) {
    bst_ulong feature_count = 0;
    const char** raw_names = nullptr;
    check_xgb(
        XGBoosterGetStrFeatureInfo(booster, "feature_name", &feature_count, &raw_names),
        "get booster feature names");

    std::vector<std::string> names;
    names.reserve(static_cast<std::size_t>(feature_count));
    for (bst_ulong i = 0; i < feature_count; ++i) {
        if (raw_names && raw_names[i] && *raw_names[i]) {
            names.emplace_back(raw_names[i]);
        }
    }
    return names;
}

std::string feature_score_config(const std::vector<std::string>& feature_names) {
    std::ostringstream oss;
    oss << R"({"importance_type":"gain")";
    if (!feature_names.empty()) {
        oss << R"(,"feature_names":[)";
        for (std::size_t i = 0; i < feature_names.size(); ++i) {
            if (i > 0) oss << ',';
            oss << '"' << feature_names[i] << '"';
        }
        oss << ']';
    }
    oss << '}';
    return oss.str();
}

class DMatrix {
public:
    DMatrix(const Eigen::MatrixXd& matrix, const std::vector<std::string>& feature_names) {
        if (matrix.rows() == 0 || matrix.cols() == 0) {
            throw std::invalid_argument("XGBoostWrapper: matrix must not be empty");
        }

        values_ = to_row_major_float(matrix);
        check_xgb(
            XGDMatrixCreateFromMat(
                values_.data(),
                static_cast<bst_ulong>(matrix.rows()),
                static_cast<bst_ulong>(matrix.cols()),
                std::numeric_limits<float>::quiet_NaN(),
                &handle_),
            "create DMatrix from Eigen matrix");

        set_feature_names(handle_, feature_names);
    }

    ~DMatrix() {
        if (handle_) {
            XGDMatrixFree(handle_);
        }
    }

    DMatrix(const DMatrix&) = delete;
    DMatrix& operator=(const DMatrix&) = delete;

    DMatrixHandle get() const { return handle_; }

private:
    DMatrixHandle handle_ = nullptr;
    std::vector<float> values_;
};

} // namespace

XGBoostWrapper::~XGBoostWrapper() {
    free_booster();
}

XGBoostWrapper::XGBoostWrapper(XGBoostWrapper&& other) noexcept
    : booster_(std::exchange(other.booster_, nullptr)),
      feature_names_(std::move(other.feature_names_)) {}

XGBoostWrapper& XGBoostWrapper::operator=(XGBoostWrapper&& other) noexcept {
    if (this != &other) {
        free_booster();
        booster_ = std::exchange(other.booster_, nullptr);
        feature_names_ = std::move(other.feature_names_);
    }
    return *this;
}

void XGBoostWrapper::train(const Eigen::MatrixXd& X_train,
                           const Eigen::VectorXd& y_train,
                           const XGBParams& params) {
    if (X_train.rows() == 0 || X_train.cols() == 0) {
        throw std::invalid_argument("XGBoostWrapper: X_train must not be empty");
    }
    if (X_train.rows() != y_train.size()) {
        throw std::invalid_argument("XGBoostWrapper: X_train rows must match y_train size");
    }
    if (!params.feature_names.empty() &&
        params.feature_names.size() != static_cast<std::size_t>(X_train.cols())) {
        throw std::invalid_argument("XGBoostWrapper: feature_names size must match X_train columns");
    }

    feature_names_ = params.feature_names.empty()
        ? default_feature_names(X_train.cols())
        : params.feature_names;

    DMatrix train_matrix(X_train, feature_names_);

    std::vector<float> labels;
    labels.reserve(static_cast<std::size_t>(y_train.size()));
    for (Eigen::Index i = 0; i < y_train.size(); ++i) {
        labels.push_back(static_cast<float>(y_train(i)));
    }

    check_xgb(
        XGDMatrixSetFloatInfo(
            train_matrix.get(),
            "label",
            labels.data(),
            static_cast<bst_ulong>(labels.size())),
        "set training labels");

    free_booster();

    DMatrixHandle matrices[] = {train_matrix.get()};
    BoosterHandle new_booster = nullptr;
    check_xgb(XGBoosterCreate(matrices, 1, &new_booster), "create booster");
    booster_ = new_booster;
    set_booster_feature_names(static_cast<BoosterHandle>(booster_), feature_names_);

    const std::pair<const char*, std::string> booster_params[] = {
        {"objective", "binary:logistic"},
        {"eval_metric", params.eval_metric},
        {"max_depth", as_param(params.max_depth)},
        {"eta", as_param(params.eta)},
        {"subsample", as_param(params.subsample)},
    };

    for (const auto& param : booster_params) {
        check_xgb(
            XGBoosterSetParam(
                static_cast<BoosterHandle>(booster_),
                param.first,
                param.second.c_str()),
            "set booster parameter");
    }

    for (int round = 0; round < params.num_rounds; ++round) {
        check_xgb(
            XGBoosterUpdateOneIter(
                static_cast<BoosterHandle>(booster_),
                round,
                train_matrix.get()),
            "update booster iteration");
    }
}

std::vector<float> XGBoostWrapper::predict(const Eigen::MatrixXd& X_test) const {
    ensure_trained("predict");
    if (!feature_names_.empty() && X_test.cols() != static_cast<Eigen::Index>(feature_names_.size())) {
        throw std::invalid_argument("XGBoostWrapper: X_test columns must match trained feature count");
    }

    DMatrix test_matrix(X_test, feature_names_);

    bst_ulong output_length = 0;
    const float* output = nullptr;
    check_xgb(
        XGBoosterPredict(
            static_cast<BoosterHandle>(booster_),
            test_matrix.get(),
            0,
            0,
            0,
            &output_length,
            &output),
        "predict probabilities");

    return std::vector<float>(output, output + output_length);
}

void XGBoostWrapper::saveModel(const std::string& path) const {
    ensure_trained("save model");
    check_xgb(XGBoosterSaveModel(static_cast<BoosterHandle>(booster_), path.c_str()),
              "save model");
}

void XGBoostWrapper::loadModel(const std::string& path) {
    free_booster();

    BoosterHandle new_booster = nullptr;
    check_xgb(XGBoosterCreate(nullptr, 0, &new_booster), "create booster for loading");
    booster_ = new_booster;

    check_xgb(XGBoosterLoadModel(static_cast<BoosterHandle>(booster_), path.c_str()),
              "load model");

    feature_names_ = get_booster_feature_names(static_cast<BoosterHandle>(booster_));
}

std::map<std::string, float> XGBoostWrapper::featureImportance() const {
    ensure_trained("feature importance");

    std::map<std::string, float> result;
    const auto config = feature_score_config(feature_names_);

    bst_ulong feature_count = 0;
    const char** out_features = nullptr;
    bst_ulong out_dim = 0;
    const bst_ulong* out_shape = nullptr;
    const float* out_scores = nullptr;

    check_xgb(
        XGBoosterFeatureScore(
            static_cast<BoosterHandle>(booster_),
            config.c_str(),
            &feature_count,
            &out_features,
            &out_dim,
            &out_shape,
            &out_scores),
        "compute gain feature importance");

    for (bst_ulong i = 0; i < feature_count; ++i) {
        if (out_features && out_features[i] && out_scores) {
            result[out_features[i]] = out_scores[i];
        }
    }

    return result;
}

void XGBoostWrapper::free_booster() noexcept {
    if (booster_) {
        XGBoosterFree(static_cast<BoosterHandle>(booster_));
        booster_ = nullptr;
    }
}

void XGBoostWrapper::ensure_trained(const char* operation) const {
    if (!booster_) {
        std::ostringstream oss;
        oss << "XGBoostWrapper: cannot " << operation << " before train/loadModel";
        throw std::runtime_error(oss.str());
    }
}

} // namespace fmcg
