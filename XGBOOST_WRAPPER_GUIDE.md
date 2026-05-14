# XGBoostWrapper Documentation

## Overview

The `XGBoostWrapper` class provides a high-level C++ interface to the XGBoost library's C API, with seamless integration for Eigen matrices. It simplifies training binary classification models, making predictions, and managing model persistence while handling all XGBoost C API complexity and error checking.

## Key Features

✅ **Simplified API** - Clean C++ interface abstracting XGBoost C API complexity  
✅ **Eigen Integration** - Native support for `Eigen::MatrixXd` and `Eigen::VectorXd`  
✅ **Error Handling** - All XGBoost calls checked with descriptive error messages  
✅ **Model Serialization** - Save/load trained models in XGBoost native format  
✅ **Feature Analysis** - Extract gain-based feature importance scores  
✅ **Configurable** - Rich parameter struct with intelligent defaults  
✅ **Type Safety** - Leverages C++ type system for correctness  
✅ **Memory Safe** - RAII pattern for resource management  

## Class Structure

### XGBParams Struct

Configuration parameters for model training.

#### Fields

| Parameter | Default | Description | Range |
|-----------|---------|-------------|-------|
| `num_rounds` | 200 | Number of boosting iterations | [1, ∞) |
| `max_depth` | 6 | Maximum tree depth | [1, ∞) |
| `eta` | 0.1 | Learning rate (shrinkage) | (0, 1] |
| `subsample` | 0.8 | Fraction of training data per tree | (0, 1] |
| `colsample_bytree` | 0.8 | Fraction of features per tree | (0, 1] |
| `lambda` | 1.0 | L2 regularization weight | [0, ∞) |
| `alpha` | 0.0 | L1 regularization weight | [0, ∞) |
| `min_child_weight` | 1.0 | Min instance weight in leaf | [0, ∞) |
| `eval_metric` | "auc" | Evaluation metric | "auc", "logloss", "error" |
| `seed` | 42 | Random seed for reproducibility | [0, ∞) |
| `verbose_eval` | 10 | Print eval every N rounds | [1, ∞) |
| `single_precision` | true | Use single-precision floats | true/false |

#### Example

```cpp
XGBParams params;
params.num_rounds = 200;
params.max_depth = 6;
params.eta = 0.1;
params.subsample = 0.8;
params.eval_metric = "auc";
```

### XGBoostWrapper Class

Main interface for model training and prediction.

#### Constructors

```cpp
XGBoostWrapper();                           // Default constructor
XGBoostWrapper(XGBoostWrapper&&) noexcept; // Move constructor
```

Copy constructor is deleted (models have expensive resources).

#### Core Methods

**Train Binary Classifier**
```cpp
bool train(const Eigen::MatrixXd& X_train,
           const Eigen::VectorXd& y_train,
           const XGBParams& params);
```

**Parameters:**
- `X_train`: Feature matrix (rows=samples, cols=features)
- `y_train`: Binary labels (0 or 1)
- `params`: Training configuration

**Returns:** `true` on success, `false` on failure

**Throws:** `std::runtime_error` on XGBoost API errors

**Example:**
```cpp
Eigen::MatrixXd X_train(1000, 20);  // 1000 samples, 20 features
Eigen::VectorXd y_train(1000);      // Binary labels
// ... fill with data ...

XGBParams params;
params.num_rounds = 200;

if (wrapper.train(X_train, y_train, params)) {
    std::cout << "Training successful\n";
} else {
    std::cout << "Training failed\n";
}
```

**Predict Probabilities**
```cpp
std::vector<float> predict(const Eigen::MatrixXd& X_test);
```

**Parameters:**
- `X_test`: Feature matrix (must have same number of columns as training)

**Returns:** Vector of predicted probabilities [0, 1]

**Throws:** 
- `std::runtime_error` if model not trained
- `std::invalid_argument` if feature dimension mismatch

**Example:**
```cpp
Eigen::MatrixXd X_test(100, 20);
auto predictions = wrapper.predict(X_test);

for (float prob : predictions) {
    bool purchase = (prob > 0.5);
    std::cout << "Probability: " << prob << "\n";
}
```

**Feature Importance**
```cpp
std::unordered_map<std::string, float> featureImportance();
```

**Returns:** Map of feature names to importance scores

**Throws:** `std::runtime_error` if model not trained

Importance is based on **gain**: the average improvement in prediction from using that feature.

**Example:**
```cpp
auto importance = wrapper.featureImportance();

// Sort by importance
std::vector<std::pair<std::string, float>> sorted(
    importance.begin(), importance.end());
std::sort(sorted.rbegin(), sorted.rend(),
    [](const auto& a, const auto& b) { return a.second < b.second; });

for (const auto& [feature, score] : sorted) {
    std::cout << feature << ": " << score << "\n";
}
```

**Save Model**
```cpp
bool saveModel(const std::string& filepath);
```

**Parameters:**
- `filepath`: Path to save model (use `.xgb` or `.model` extension)

**Returns:** `true` on success, `false` otherwise

**Throws:** `std::invalid_argument` if filepath empty

Uses XGBoost's native binary format, portable across machines.

**Example:**
```cpp
wrapper.train(X_train, y_train, params);
wrapper.saveModel("model.xgb");
```

**Load Model**
```cpp
bool loadModel(const std::string& filepath);
```

**Parameters:**
- `filepath`: Path to previously saved model

**Returns:** `true` on success, `false` otherwise

**Throws:** `std::invalid_argument` if file not found

**Example:**
```cpp
XGBoostWrapper wrapper;
wrapper.loadModel("model.xgb");
auto predictions = wrapper.predict(X_test);
```

#### Utility Methods

**Check Model Status**
```cpp
bool isModelLoaded() const;
```

**Get Number of Features**
```cpp
int getNumFeatures() const;
```

Returns `-1` if model not trained/loaded.

**Get Feature Names**
```cpp
const std::vector<std::string>& getFeatureNames() const;
```

Returns auto-generated names (e.g., "feature_0", "feature_1") if not set.

**Set Feature Names**
```cpp
void setFeatureNames(const std::vector<std::string>& names);
```

**Parameters:**
- `names`: Vector of feature names (recommended size = num_features)

**Example:**
```cpp
wrapper.setFeatureNames({"price", "rating", "clicks", "time_on_page"});
auto importance = wrapper.featureImportance();
// Output includes readable feature names
```

**Get Training Statistics**
```cpp
const std::unordered_map<std::string, double>& getTrainingStats() const;
```

Returns metrics (AUC, logloss, etc.) from final training round.

**Example:**
```cpp
wrapper.train(X_train, y_train, params);
auto stats = wrapper.getTrainingStats();
std::cout << "Final AUC: " << stats["auc"] << "\n";
```

## Typical Workflow

```cpp
#include "ml_models/XGBoostWrapper.h"
#include <Eigen/Dense>

using namespace ConsumerAI::ML;

// 1. Prepare data
Eigen::MatrixXd X_train = /* 1000x20 matrix */;
Eigen::VectorXd y_train = /* 1000 binary labels */;
Eigen::MatrixXd X_test = /* 200x20 matrix */;

// 2. Configure parameters
XGBParams params;
params.num_rounds = 200;
params.max_depth = 6;
params.eta = 0.1;

// 3. Create wrapper and train
XGBoostWrapper wrapper;
wrapper.setFeatureNames({"f1", "f2", ..., "f20"});
wrapper.train(X_train, y_train, params);

// 4. Make predictions
auto predictions = wrapper.predict(X_test);

// 5. Analyze importance
auto importance = wrapper.featureImportance();

// 6. Save model
wrapper.saveModel("model.xgb");

// 7. Later: load and reuse
XGBoostWrapper wrapper2;
wrapper2.loadModel("model.xgb");
auto pred2 = wrapper2.predict(X_new);
```

## Error Handling

All XGBoost C API calls are wrapped with error checking:

```cpp
try {
    wrapper.train(X, y, params);
} catch (const std::runtime_error& e) {
    std::cerr << "XGBoost error: " << e.what() << "\n";
}

try {
    auto predictions = wrapper.predict(X_test);
} catch (const std::invalid_argument& e) {
    std::cerr << "Invalid input: " << e.what() << "\n";
}
```

**Common Errors:**

| Error | Cause | Solution |
|-------|-------|----------|
| `Feature dimension mismatch` | Test features ≠ training features | Ensure `X_test.cols() == X_train.cols()` |
| `Model not trained` | Predict before training | Call `train()` first or `loadModel()` |
| `XGBoost error: ...` | XGBoost API call failed | Check input data validity |
| `Filepath cannot be empty` | Empty string to save/load | Provide valid file path |

## Performance Characteristics

| Aspect | Notes |
|--------|-------|
| **Training Time** | O(num_rounds × samples × features); typically seconds for 1K+ samples |
| **Prediction Time** | O(num_trees × tree_depth); typically ms per 1000 samples |
| **Memory** | O(samples × features) for training data; model size ~1-100 MB |
| **Scalability** | Efficient for up to 10M+ samples with feature subsampling |

### Memory Usage Example
```
1000 samples × 100 features:
- Eigen matrix (double): 1000 × 100 × 8 bytes = 800 KB
- Converted to float for XGBoost: 400 KB
- Trained model (200 rounds): ~20-50 MB
```

## Parameter Tuning Guidelines

**For Speed:**
- Reduce `num_rounds` (50-100)
- Reduce `max_depth` (3-4)
- Increase `eta` (0.3+)
- Increase `subsample` (1.0)

**For Accuracy:**
- Increase `num_rounds` (500+)
- Increase `max_depth` (6-10)
- Reduce `eta` (0.01-0.05)
- Reduce `subsample` (0.5-0.8)
- Adjust regularization (`lambda`, `alpha`)

**For Generalization:**
- Reduce `subsample` and `colsample_bytree`
- Increase `lambda` and `min_child_weight`
- Use early stopping (external logic)

## Data Preparation

### Input Requirements

**Features (X):**
- Type: `Eigen::MatrixXd` (double precision)
- Dimensions: (num_samples, num_features)
- Missing values: Handle before passing
- Scale: Works with any scale; no normalization required

**Labels (y):**
- Type: `Eigen::VectorXd` (double precision)
- Values: 0 or 1 (binary classification)
- Size: Must equal `X.rows()`

### Typical Preprocessing
```cpp
// Load data
auto [X_raw, y_raw] = loadData(...);

// Handle missing values (if any)
X_raw = imputeMissing(X_raw);

// Optional: normalize features
X_raw = (X_raw.rowwise() - X_raw.colwise().mean())
        .array().rowwise() / 
        (X_raw.colwise().maxCoeff() - X_raw.colwise().minCoeff()).array();

// Train
XGBoostWrapper wrapper;
wrapper.train(X_raw.leftCols(actual_features), y_raw, params);
```

## Integration with Feature Extractors

### With SalesFeatureExtractor
```cpp
// Get sales features
SalesFeatureExtractor sales_ext;
auto sales_features = sales_ext.extractFeatures(records, contextLoader);

// Use with XGBoost
XGBoostWrapper wrapper;
wrapper.train(sales_features.matrix, y_train, params);
```

### With TextFeatureExtractor
```cpp
// Get text features (TF-IDF)
TextFeatureExtractor text_ext;
auto [tfidf, ngrams, velocity] = text_ext.extractAllFeatures(reviews, keywords);

// Convert sparse to dense for XGBoost
Eigen::MatrixXd dense_features = convertSparseToDense(tfidf);
wrapper.train(dense_features, y_train, params);
```

## Building & Linking

### CMakeLists.txt
```cmake
find_package(xgboost REQUIRED)
find_package(Eigen3 REQUIRED)

target_link_libraries(your_target
    xgboost
    Eigen3::Eigen
)
```

### Installation

**Ubuntu:**
```bash
apt-get install libxgboost-dev
```

**macOS:**
```bash
brew install xgboost
```

**Windows/Building from Source:**
```bash
git clone https://github.com/dmlc/xgboost.git
cd xgboost
mkdir build
cd build
cmake ..
cmake --build .
sudo cmake --install .
```

## Examples

See `example_xgboost_wrapper.cpp` for comprehensive examples including:

1. **Basic Training and Prediction** - Train model and evaluate accuracy
2. **Feature Importance** - Analyze top features
3. **Model Persistence** - Save and load models
4. **Custom Parameters** - Fine-tune hyperparameters
5. **Error Handling** - Demonstrate error cases
6. **Real-World Scenario** - End-to-end purchase prediction

## Limitations & Gotchas

1. **Binary Classification Only** - Multi-class not supported in this wrapper
2. **Single DMatrix** - Cannot train on multiple data sources simultaneously
3. **No Cross-Validation** - Implement externally if needed
4. **Feature Importance** - Measure is "gain", not "split"; interpretation needed
5. **Memory-to-GPU** - CPU-only; GPU support requires XGBoost compiled with GPU
6. **Reproducibility** - Set `seed` parameter for deterministic results

## Future Enhancements

Possible improvements:
- Multi-class classification support
- GPU acceleration integration
- K-fold cross-validation wrapper
- Early stopping implementation
- Custom objective functions
- Learning curve generation
- Model interpretation utilities

## Related Classes

- `SalesFeatureExtractor` - Generate sales-based features
- `TextFeatureExtractor` - Generate text-based features
- `FeatureExtractor` - Consumer data feature extraction

## See Also

- [example_xgboost_wrapper.cpp](../example_xgboost_wrapper.cpp) - Complete examples
- [XGBoost Documentation](https://xgboost.readthedocs.io/)
- [Eigen Documentation](https://eigen.tuxfamily.org/)
