# ConsumerAI Usage Guide

## Quick Start

### Prerequisites

- CMake 3.15 or higher
- C++17 compatible compiler (GCC 7+, Clang 5+, MSVC 2017+)
- OpenCV
- Eigen3

### Building the Project

```bash
# Clone or navigate to the project directory
cd "c:\Nirmal Bala\Forge MAMEEE!!!!!"

# Create build directory
mkdir build
cd build

# Configure with CMake
cmake ..

# Build the project
cmake --build .

# Run the executable
.\bin\consumer_ai.exe
```

## Basic Usage

### 1. Initialize the API

```cpp
#include "api/FMCGAPI.h"

using namespace ConsumerAI::API;

FMCGAPI api;
api.initialize("config/config.ini");
```

### 2. Ingest Consumer Data

```cpp
// Load from CSV
auto response = api.ingestData("data/consumers.csv", "csv");

// Load from JSON
auto response = api.ingestData("data/consumers.json", "json");

// Load from Database
auto response = api.ingestData("SELECT * FROM consumers", "database");
```

### 3. Predict Purchasing Behavior

```cpp
// Single consumer prediction
auto response = api.predictPurchasingBehavior(consumerDataJson);

// Batch prediction
std::vector<std::string> consumerDataList = {consumer1, consumer2, consumer3};
auto response = api.predictBatch(consumerDataList);
```

### 4. Analyze Market Trends

```cpp
// Analyze trends from time series data
auto response = api.analyzeTrends(timeSeriesDataJson);

// Detect emerging patterns
auto response = api.detectEmergingPatterns(marketDataJson);

// Get seasonal insights for a region
auto response = api.getSeasonalInsights("north");
```

### 5. Get Product Recommendations

```cpp
// General recommendations based on trends
auto response = api.getRecommendations(preferencesJson);

// Personalized recommendations for a consumer
auto response = api.getPersonalizedRecommendations("consumer_id_123");

// Innovation suggestions
auto response = api.suggestInnovations(trendsDataJson);
```

### 6. Access Consumer Preferences

```cpp
// Get preferences by category
auto response = api.getConsumerPreferences("food");

// Get regional profile
auto response = api.getRegionalProfile("south");

// Update preferences
auto response = api.updatePreferences(newPreferencesJson);
```

## Advanced Usage

### Using Individual Modules

#### Data Ingestion

```cpp
#include "data_ingestion/DataIngestion.h"

using namespace ConsumerAI::DataIngestion;

DataIngestion ingestion;
ingestion.initialize("config/config.ini");

// Load from CSV
auto data = ingestion.loadFromCSV("data/consumers.csv");

// Load from JSON
auto data = ingestion.loadFromJSON("data/consumers.json");

// Merge multiple sources
std::vector<std::vector<ConsumerData>> sources = {csvData, jsonData};
auto mergedData = ingestion.mergeDataSources(sources);

// Validate and filter
auto validData = ingestion.filterInvalidData(mergedData);
```

#### Preprocessing

```cpp
#include "preprocessing/DataPreprocessor.h"
#include "preprocessing/DataCleaner.h"

using namespace ConsumerAI::Preprocessing;

DataPreprocessor preprocessor;
preprocessor.setNormalizationMethod("minmax");

// Process data
auto processedData = preprocessor.process(rawData);

// Clean data
DataCleaner cleaner;
auto cleanedData = cleaner.removeOutliers(rawData, "income");
auto deduplicatedData = cleaner.removeDuplicates(rawData);

// Extract features
FeatureExtractor extractor;
auto features = extractor.extractAllFeatures(consumerData);
```

#### ML Models

```cpp
#include "ml_models/PurchasePredictor.h"
#include "ml_models/RandomForest.h"
#include "ml_models/NeuralNetwork.h"

using namespace ConsumerAI::MLModels;

// Purchase Predictor
PurchasePredictor predictor;
predictor.train(trainingData);
auto prediction = predictor.predict(consumerData);

// Random Forest
RandomForest rf(100, 10); // 100 trees, max depth 10
rf.train(trainingData, labels);
auto prediction = rf.predict(features);

// Neural Network
std::vector<int> layers = {64, 32, 16, 1};
NeuralNetwork nn(layers);
nn.setActivationFunction("relu");
nn.train(inputs, targets, 1000, 0.01);
auto prediction = nn.predict(inputVector);

// Time Series Forecasting
TimeSeriesForecaster forecaster;
auto forecast = forecaster.forecast(timeSeriesData, 30); // 30-day forecast
```

#### Trend Analysis

```cpp
#include "trend_analysis/TrendAnalyzer.h"
#include "trend_analysis/PatternDetector.h"
#include "trend_analysis/SeasonalityAnalyzer.h"

using namespace ConsumerAI::TrendAnalysis;

// Analyze trends
TrendAnalyzer analyzer;
auto trends = analyzer.analyzeTrends(marketData);
auto patterns = analyzer.detectEmergingPatterns(marketData);

// Detect patterns
PatternDetector detector;
auto allPatterns = detector.detectPatterns(data);
auto seasonalPatterns = detector.detectSeasonalPatterns(data);

// Seasonality analysis
SeasonalityAnalyzer seasonality;
auto seasonalComponents = seasonality.analyzeSeasonality(data);
auto festivalImpacts = seasonality.analyzeFestivalImpact(data);
```

#### Recommendations

```cpp
#include "recommendation/RecommendationEngine.h"
#include "recommendation/ProductInnovator.h"

using namespace ConsumerAI::Recommendation;

// Generate recommendations
RecommendationEngine engine;
engine.setRecommendationStrategy("hybrid");
auto recommendations = engine.generateRecommendations(trends, preferences);

// Product innovation
ProductInnovator innovator;
auto concepts = innovator.generateProductConcepts(trends, preferences);
auto gaps = innovator.identifyInnovationGaps(preferences, trends);
auto optimized = innovator.optimizeForIndianMarket(concept);
```

#### Consumer Preferences

```cpp
#include "consumer_preferences/IndianPreferences.h"
#include "consumer_preferences/RegionalAnalyzer.h"

using namespace ConsumerAI::ConsumerPreferences;

// Access preferences
IndianPreferences prefs;
prefs.loadPreferences("data/preferences.db");
auto categoryPrefs = prefs.getPreferencesByCategory("food");
auto regionalPrefs = prefs.getPreferencesByRegion("north");

// Regional analysis
RegionalAnalyzer analyzer;
auto insights = analyzer.analyzeRegion("south");
auto culturalFactors = analyzer.identifyCulturalFactors("north");
auto opportunities = analyzer.identifyRegionalOpportunities("west");
```

## Configuration

### Config File Structure (config/config.ini)

```ini
# Data Sources
data.source=data/sample_consumers.csv
data.type=csv
data.backup_enabled=true

# Model Configuration
model.type=neural_network
model.epochs=1000
model.learning_rate=0.01
model.batch_size=32

# API Configuration
api.port=8080
api.host=localhost
api.enable_cors=true

# Logging
log.level=INFO
log.file=logs/consumer_ai.log
log.console_output=true

# Indian Market Settings
indian_market.festival_aware=true
indian_market.regional_adaptation=true
```

### Programmatic Configuration

```cpp
#include "utils/ConfigManager.h"

using namespace ConsumerAI::Utils;

ConfigManager& config = ConfigManager::getInstance();
config.loadConfig("config/config.ini");

// Get values
std::string dataPath = config.getString("data.source");
int port = config.getInt("api.port");
double learningRate = config.getDouble("model.learning_rate");
bool enableCors = config.getBool("api.enable_cors");

// Set values
config.setString("data.source", "new_data.csv");
config.setInt("api.port", 9090);
```

## Logging

```cpp
#include "utils/Logger.h"

using namespace ConsumerAI::Utils;

// Get logger instance
Logger& logger = Logger::getInstance();

// Configure
logger.setLogLevel(LogLevel::INFO);
logger.setLogFile("logs/app.log");
logger.enableConsoleOutput(true);
logger.enableFileOutput(true);

// Log messages
logger.debug("Debug message");
logger.info("Info message");
logger.warning("Warning message");
logger.error("Error message");
logger.critical("Critical message");

// Or use macros
LOG_INFO("Processing started");
LOG_ERROR("Failed to load data");
```

## Data Formats

### CSV Format

```csv
consumerId,region,city,age,gender,income,purchaseHistory,timestamp
C001,north,Delhi,28,male,75000,"electronics,food,apparel",2024-01-15
C002,south,Bangalore,32,female,85000,"personal_care,food,home_care",2024-01-16
```

### JSON Format

```json
[
  {
    "consumerId": "C001",
    "region": "north",
    "city": "Delhi",
    "age": 28,
    "gender": "male",
    "income": 75000,
    "purchaseHistory": ["electronics", "food", "apparel"],
    "preferences": {
      "food": 0.8,
      "electronics": 0.7,
      "apparel": 0.6
    },
    "timestamp": "2024-01-15"
  }
]
```

## API Response Format

All API responses follow this structure:

```json
{
  "success": true,
  "message": "Success message",
  "data": {
    // Response-specific data
  },
  "statusCode": 200
}
```

## Examples

### Example 1: Complete Analysis Pipeline

```cpp
#include "api/FMCGAPI.h"

int main() {
    // Initialize
    FMCGAPI api;
    api.initialize("config/config.ini");
    
    // Ingest data
    api.ingestData("data/consumers.csv", "csv");
    
    // Analyze trends
    auto trends = api.analyzeTrends("data/sales_data.json");
    
    // Get recommendations
    auto recs = api.getRecommendations("data/preferences.json");
    
    // Shutdown
    api.shutdown();
    
    return 0;
}
```

### Example 2: Custom Model Training

```cpp
#include "ml_models/NeuralNetwork.h"
#include "preprocessing/DataPreprocessor.h"

int main() {
    // Load and preprocess data
    DataPreprocessor preprocessor;
    auto processedData = preprocessor.loadAndProcess("data/training.csv");
    
    // Create neural network
    std::vector<int> layers = {64, 32, 16, 1};
    NeuralNetwork nn(layers);
    nn.setActivationFunction("relu");
    nn.setLossFunction("mse");
    
    // Train
    nn.train(inputs, targets, 1000, 0.01);
    
    // Save model
    nn.saveModel("models/my_model.bin");
    
    return 0;
}
```

### Example 3: Regional Analysis

```cpp
#include "consumer_preferences/RegionalAnalyzer.h"

int main() {
    RegionalAnalyzer analyzer;
    
    // Analyze all regions
    auto allInsights = analyzer.analyzeAllRegions();
    
    // Compare regions
    auto comparison = analyzer.compareRegions("north", "south");
    
    // Find opportunities
    auto opportunities = analyzer.identifyRegionalOpportunities("west");
    
    return 0;
}
```

## Testing

Run the test suite:

```bash
cd build
ctest
```

Or run specific tests:

```bash
./bin/tests.exe
```

## Troubleshooting

### Build Issues

- **OpenCV not found**: Install OpenCV and set CMAKE_PREFIX_PATH
- **Eigen3 not found**: Install Eigen3 or set EIGEN3_INCLUDE_DIR

### Runtime Issues

- **Config file not found**: Ensure config/config.ini exists
- **Data file not found**: Check file paths in configuration
- **Model not trained**: Call train() before predict()

### Performance Issues

- **Slow predictions**: Use batch processing for large datasets
- **High memory usage**: Process data in chunks
- **Slow training**: Reduce epochs or use smaller model

## Best Practices

1. **Always validate data** before processing
2. **Use batch operations** for large datasets
3. **Save trained models** for reuse
4. **Monitor logs** for errors and warnings
5. **Configure appropriate log levels** for production
6. **Use regional profiles** for market-specific analysis
7. **Consider festival seasons** in trend analysis
8. **Regularly update preference database** with new data

## Support

For issues or questions:
1. Check the logs in `logs/consumer_ai.log`
2. Review the configuration in `config/config.ini`
3. Consult the architecture documentation in `ARCHITECTURE.md`
