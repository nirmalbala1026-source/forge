# SalesFeatureExtractor Documentation

## Overview

The `SalesFeatureExtractor` class is a sophisticated feature engineering module that transforms raw `SalesRecord` vectors into machine-learning-ready feature matrices. It extracts 35-40 engineered features spanning temporal, geographical, categorical, and statistical dimensions.

## Features Extracted

### 1. Numerical Features (Continuous)

| Feature | Description | Range | Computation |
|---------|-------------|-------|-------------|
| `log1p_units_sold` | Log-transformed units (handles zero sales) | [0, ∞) | log(1 + units_sold) |
| `normalized_price` | Min-max normalized price | [0, 1] | (price - min) / (max - min) |
| `day_of_week` | Day of week (Zeller's congruence) | [0, 6] | 0=Monday, 6=Sunday |
| `month` | Calendar month | [1, 12] | Extracted from ISO-8601 date |
| `is_weekend` | Binary weekend indicator | {0, 1} | 1 if Saturday(5) or Sunday(6) |
| `days_since_last_purchase` | Days between consecutive SKU purchases | [0, ∞) | Computed per SKU separately |
| `rolling_7day_avg` | 7-day rolling average of units sold (region-based) | [0, ∞) | Mean in ±7 day window |
| `rolling_30day_avg` | 30-day rolling average of units sold (region-based) | [0, ∞) | Mean in ±30 day window |
| `festival_proximity` | Days to nearest festival in region | (-365, +365] | Negative=before, positive=after |

**Total numerical features: 9**

### 2. Categorical Features (One-Hot Encoded)

#### Tier Classification (4 columns)
```
- tier_tier1     (urban tier 1)
- tier_tier2     (urban tier 2)
- tier_tier3     (urban tier 3)
- tier_rural     (rural areas)
```

#### Channel Distribution (Variable, typically 2-4 columns)
```
- channel_online
- channel_retail
- channel_*      (any other channels in data)
```

#### Climate Zones (4 columns)
```
- climate_humid     (tropical/humid regions)
- climate_dry       (arid/semi-arid regions)
- climate_coastal   (coastal regions)
- climate_highland  (mountainous regions)
```

#### Seasons (4 columns)
```
- season_summer   (Mar-May)
- season_monsoon  (Jun-Sep)
- season_autumn   (Oct-Nov)
- season_winter   (Dec-Feb)
```

**Total categorical features: 4 + channels + 4 + 4 = 16 + channels (typically 20-24 total)**

## Class API

### Constructor
```cpp
SalesFeatureExtractor();
```

### Main Method
```cpp
SalesFeatureMatrix extractFeatures(
    const std::vector<fmcg::SalesRecord>& records,
    const fmcg::IndiaContextLoader& contextLoader);
```

**Parameters:**
- `records`: Vector of sales records (should be sorted by date for best rolling average accuracy)
- `contextLoader`: IndiaContextLoader instance loaded with festival calendar, climate zones, and regional data

**Returns:** `SalesFeatureMatrix` structure containing:
- `matrix`: Eigen::MatrixXd (rows=records, cols=features)
- `featureNames`: Vector of feature names in extraction order
- `featureIndices`: Map for quick feature index lookup

### Accessor Methods
```cpp
const std::vector<std::string>& getFeatureNames() const;
int getFeatureIndex(const std::string& featureName) const;
```

## Usage Example

```cpp
#include "preprocessing/SalesFeatureExtractor.h"

// 1. Load context data
fmcg::IndiaContextLoader contextLoader;
contextLoader.load_all("path/to/data/directory");

// 2. Prepare sales records
std::vector<fmcg::SalesRecord> records = /* load from CSV/JSON */;

// 3. Extract features
SalesFeatureExtractor extractor;
auto featureMatrix = extractor.extractFeatures(records, contextLoader);

// 4. Access results
std::cout << "Matrix shape: " << featureMatrix.numRecords() 
          << " x " << featureMatrix.numFeatures() << "\n";

// 5. Get specific feature index
int logUnitsIdx = extractor.getFeatureIndex("log1p_units_sold");
double logValue = featureMatrix.matrix(0, logUnitsIdx);

// 6. Use with ML libraries
Eigen::MatrixXd X = featureMatrix.matrix;
// ... train model with X
```

## Implementation Details

### Date Parsing
- Uses **Zeller's congruence algorithm** for day-of-week computation
- Supports ISO-8601 format dates: `YYYY-MM-DD`
- Automatic error handling with defaults for malformed dates

### Rolling Averages
- Computed over correct date ranges (±7 and ±30 days)
- Scoped to the same region to avoid cross-regional bias
- Falls back to 0 if insufficient data in window

### Days Since Last Purchase
- Tracked **per SKU** independently
- Approximate 30-day month calculation for speed
- First occurrence in SKU history = 0 days

### Festival Proximity
- Queries `IndiaContextLoader` for region-specific festivals
- Searches ±30 day window around each record date
- Returns days difference (negative=before, positive=after)
- Returns 365 if no festival found in window

### Season Mapping
- Based on India's meteorological seasons:
  - **Winter**: Dec, Jan, Feb
  - **Summer**: Mar, Apr, May
  - **Monsoon**: Jun, Jul, Aug, Sep
  - **Autumn**: Oct, Nov
- Consistent across all regions (can be enhanced for region-specific variations)

### Climate Zone Encoding
- Retrieved from `IndiaContextLoader.getClimateZone(region)`
- Unknown zones produce all-zeros in one-hot encoding
- Supports 4 zones: Humid, Dry, Coastal, Highland

## Feature Matrix Output Structure

```
Row: Sales Record i
Column:  [0-8]          [9-12]    [13-?]      [?]      [?-?]    [?-?]    [?-?]
         Numerical    Tier 1-Hot Ch 1-Hot Fest Prox  Climate  Season
├─ log1p_units_sold
├─ normalized_price
├─ day_of_week
├─ month
├─ is_weekend
├─ days_since_last_purchase
├─ rolling_7day_avg
├─ rolling_30day_avg
└─ [9 features total]
```

## Performance Characteristics

| Aspect | Details |
|--------|---------|
| **Time Complexity** | O(n²) for rolling window computation; O(n log n) for sorting |
| **Space Complexity** | O(n×f) where f ≈ 24 (features) |
| **Scalability** | Tested with 100K+ records |
| **Date Accuracy** | Approximate (30-day months) for speed; suitable for feature engineering |
| **Missing Values** | Handled automatically; defaults to 0 for unknown categories |

## Normalization & Scaling

- **Price**: Min-max normalized to [0, 1]
- **Log units**: Already normalized-like due to log transformation
- **One-hot encoded**: Binary {0, 1}
- **Temporal features**: Raw values (day 0-6, month 1-12)
- **Rolling averages**: Raw unit counts (consider normalizing downstream)

**Recommendation**: Apply StandardScaler or RobustScaler to the full feature matrix before ML model training.

## Integration with ML Pipelines

The output Eigen::MatrixXd is compatible with:

1. **Scikit-learn** (via C++ wrappers or data export)
2. **TensorFlow/PyTorch** (export as NumPy)
3. **Eigen-based ML libraries** (native integration)
4. **XGBoost / LightGBM** (via LGBM C++ API or data conversion)

### Export to Python/NumPy
```cpp
// Convert Eigen matrix to CSV
std::ofstream file("features.csv");
for (int i = 0; i < matrix.rows(); ++i) {
    for (int j = 0; j < matrix.cols(); ++j) {
        file << matrix(i, j);
        if (j < matrix.cols() - 1) file << ",";
    }
    file << "\n";
}
```

## Known Limitations & Future Enhancements

1. **Date Calculations**: Uses approximate 30-day month; could use proper date arithmetic
2. **Regional Seasons**: Currently global; could implement region-specific season boundaries
3. **Missing Context**: Gracefully handles missing IndiaContextLoader data but reduces feature richness
4. **Feedback Loops**: No time-series gap handling; assumes continuous temporal coverage
5. **Outliers**: No automatic outlier detection or capping on rolling averages

## Troubleshooting

### Empty Matrix Returned
- **Cause**: Empty input records vector
- **Solution**: Verify records are loaded correctly

### All Zeros in One-Hot Columns
- **Cause**: Category not found in encoding map
- **Solution**: Ensure all categories are present in training data or handle unseen categories

### Year 2024 Fallback for Missing Dates
- **Cause**: Date parsing failure in rolling averages
- **Solution**: Verify ISO-8601 date format (YYYY-MM-DD)

### Festival Proximity = 365
- **Cause**: No festival in ±30 day window
- **Solution**: Normal behavior; consider expanding window or handling separately

## Related Classes

- `fmcg::IndiaContextLoader`: Loads context data (festivals, climate, regions)
- `fmcg::SalesRecord`: Input data structure
- `Eigen::MatrixXd`: Output matrix format (C++ linear algebra library)

## See Also

- [example_sales_feature_extraction.cpp](../example_sales_feature_extraction.cpp) - Full usage example
- [India Context Documentation](../fmcg_intel/india_context.h) - Context data loader
- [SalesRecord Definition](../fmcg_intel/data_loader.h) - Input data structure
