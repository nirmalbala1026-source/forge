# ConsumerAI Architecture Documentation

## Overview

ConsumerAI is a comprehensive C++ AI system designed for analyzing consumer data to predict purchasing behaviors, identify emerging trends, and recommend product innovations tailored to Indian consumer preferences. The system is specifically built to help FMCG companies create products that better meet local needs and preferences.

## System Architecture

```
┌─────────────────────────────────────────────────────────────┐
│                     FMCG API Layer                          │
│  (REST API Interface for FMCG Companies)                   │
└────────────────────┬────────────────────────────────────────┘
                     │
┌────────────────────┴────────────────────────────────────────┐
│                   Core Modules                              │
├─────────────────────────────────────────────────────────────┤
│  Data Ingestion  │  Preprocessing  │  ML Models             │
│  - CSV Reader    │  - Data Cleaner │  - Purchase Predictor  │
│  - JSON Reader   │  - Feature Ext │  - Random Forest       │
│  - DB Connector │  - Normalizer   │  - Neural Network      │
│                  │                 │  - Time Series         │
├─────────────────────────────────────────────────────────────┤
│  Trend Analysis │  Recommendation │  Consumer Preferences   │
│  - Trend Analyzer│  - Rec Engine   │  - Indian Preferences  │
│  - Pattern Det   │  - Product Innov│  - Regional Analyzer   │
│  - Seasonality   │                 │                        │
└─────────────────────────────────────────────────────────────┘
                     │
┌────────────────────┴────────────────────────────────────────┐
│                   Utilities                                 │
│  - Logger  │  - Config Manager  │  - File I/O              │
└─────────────────────────────────────────────────────────────┘
```

## Module Descriptions

### 1. Data Ingestion Module

**Purpose**: Load consumer data from multiple sources

**Components**:
- **CSVReader**: Reads consumer data from CSV files
- **JSONReader**: Parses JSON-formatted consumer data
- **DatabaseConnector**: Connects to SQL databases for data retrieval
- **DataIngestion**: Orchestrates data loading from all sources

**Key Features**:
- Multi-format data support (CSV, JSON, Database)
- Data validation and integrity checks
- Duplicate detection and removal
- Source tracking and statistics

### 2. Preprocessing Module

**Purpose**: Clean and transform raw data for ML models

**Components**:
- **DataPreprocessor**: Main preprocessing pipeline
- **DataCleaner**: Handles missing values, outliers, and anomalies
- **FeatureExtractor**: Extracts numerical, behavioral, and temporal features

**Key Features**:
- Missing value imputation
- Outlier detection and removal
- Feature normalization (Min-Max, Z-Score)
- Categorical encoding
- Feature engineering (RFM, demographic features)

### 3. ML Models Module

**Purpose**: Predict purchasing behaviors and forecast trends

**Components**:
- **PurchasePredictor**: Logistic regression for purchase prediction
- **RandomForest**: Ensemble method for classification/regression
- **NeuralNetwork**: Deep learning model for complex patterns
- **TimeSeriesForecaster**: ARIMA, exponential smoothing, Prophet-style forecasting

**Key Features**:
- Multiple model architectures
- Model persistence (save/load)
- Hyperparameter configuration
- Performance metrics (accuracy, precision, recall, F1)

### 4. Trend Analysis Module

**Purpose**: Identify market trends and emerging patterns

**Components**:
- **TrendAnalyzer**: Analyzes directional trends in market data
- **PatternDetector**: Detects seasonal, cyclical, and anomaly patterns
- **SeasonalityAnalyzer**: Specialized for Indian festival seasons

**Key Features**:
- Trend classification (upward, downward, stable)
- Seasonal pattern detection
- Festival impact analysis (Diwali, Holi, Pongal, etc.)
- Cross-category trend correlation
- Regional trend analysis

### 5. Recommendation Module

**Purpose**: Generate product recommendations and innovation suggestions

**Components**:
- **RecommendationEngine**: Main recommendation logic
- **ProductInnovator**: Generates product concepts and innovation gaps

**Key Features**:
- Trend-aligned recommendations
- Personalized suggestions
- Market opportunity identification
- Product concept generation
- Indian market optimization
- Regional adaptation

### 6. Consumer Preferences Module

**Purpose**: Manage Indian consumer preference database

**Components**:
- **IndianPreferences**: Core preference database
- **RegionalAnalyzer**: Regional cultural and preference analysis

**Key Features**:
- Regional profiles (North, South, East, West India)
- Demographic segmentation (Youth, Middle-aged, Senior)
- Cultural factor analysis
- Festival calendar integration
- Price sensitivity by region

### 7. API Module

**Purpose**: Provide REST API interface for FMCG companies

**Components**:
- **FMCGAPI**: Main API endpoint handler

**Key Features**:
- Data ingestion endpoints
- Prediction endpoints
- Trend analysis endpoints
- Recommendation endpoints
- Preference management endpoints
- Batch processing support

### 8. Utilities Module

**Purpose**: Common utilities for the system

**Components**:
- **Logger**: Thread-safe logging with multiple levels
- **ConfigManager**: Configuration file management

**Key Features**:
- Configurable log levels
- File and console output
- INI-style configuration
- Runtime configuration updates

## Data Flow

```
1. Data Ingestion
   Raw Data (CSV/JSON/DB) → ConsumerData Objects

2. Preprocessing
   ConsumerData → ProcessedData (normalized features)

3. ML Models
   ProcessedData → Predictions/Forecasts

4. Trend Analysis
   TimeSeriesData → Trends/Patterns

5. Recommendations
   Trends + Preferences → Product Recommendations

6. API Response
   Results → JSON Response → FMCG Company
```

## Indian Market Specific Features

### Regional Adaptation
- **North India**: Festive orientation, family-centric, traditional values
- **South India**: Quality focus, health-conscious, brand loyalty
- **East India**: Cultural tradition, value-seeking, artisan preference
- **West India**: Business orientation, modern lifestyle, brand awareness

### Festival Calendar Integration
- Diwali (October-November): 25% sales increase in sweets, gifts, home decor
- Holi (March): 15% increase in colors, sweets, beverages
- Navratri (September-October): 20% increase in apparel, food, decorations
- Pongal (January): 18% increase in food, sweets, gifts
- Eid (Varies): 20% increase in food, apparel, gifts
- Christmas (December): 22% increase in gifts, decorations, food

### Demographic Segmentation
- **Youth (18-30)**: Trend-focused, digital-first, price-sensitive
- **Middle-aged (31-50)**: Quality-focused, family-oriented, hybrid shopping
- **Senior (51+)**: Trust-focused, traditional, store-oriented

## Technology Stack

- **Language**: C++17
- **Build System**: CMake 3.15+
- **Libraries**:
  - OpenCV (data processing)
  - Eigen3 (linear algebra)
  - nlohmann/json (JSON parsing - recommended)
- **Testing**: Custom test framework

## Performance Considerations

- **Batch Processing**: Supports batch predictions for large datasets
- **Model Caching**: Trained models can be saved and loaded
- **Memory Management**: Efficient data structures for large datasets
- **Thread Safety**: Logger and critical sections are thread-safe

## Extension Points

The system is designed for extensibility:

1. **Custom Data Sources**: Add new readers to DataIngestion module
2. **Additional ML Models**: Implement new models in MLModels module
3. **Custom Trend Algorithms**: Extend TrendAnalysis module
4. **Regional Customization**: Add regions to ConsumerPreferences module
5. **API Endpoints**: Extend FMCGAPI for new functionality

## Security Considerations

- API key authentication (configurable)
- Input validation at all endpoints
- Secure configuration management
- Database connection encryption (implementation-dependent)

## Deployment Architecture

```
┌─────────────────┐
│   FMCG Company  │
│   Application   │
└────────┬────────┘
         │ HTTP/REST
┌────────▼────────┐
│  ConsumerAI     │
│  API Server     │
└────────┬────────┘
         │
┌────────▼────────┐
│  Data Storage   │
│  (CSV/JSON/DB)  │
└─────────────────┘
```

## Monitoring and Logging

- Comprehensive logging at all levels (DEBUG, INFO, WARNING, ERROR, CRITICAL)
- Configurable log output (file, console, or both)
- Request/response logging for API calls
- Model training progress tracking
- Data quality metrics

## Future Enhancements

1. **Real-time Data Processing**: Stream processing for live data
2. **Advanced NLP**: Text analysis for product reviews
3. **Image Recognition**: Product image analysis
4. **Graph Database**: Relationship mapping between consumers and products
5. **Distributed Computing**: Support for cluster deployment
6. **Web Dashboard**: Visual analytics interface
