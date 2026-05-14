# ConsumerAI - Indian Market Intelligence System

A comprehensive C++ AI system for analyzing consumer data to predict purchasing behaviors, identify emerging trends, and recommend product innovations tailored to Indian consumer preferences. The system helps FMCG companies create products that better meet local needs and preferences.

## 🎯 Key Features

- **Multi-source Data Ingestion**: CSV, JSON, Database APIs
- **Predictive Analytics**: Purchase behavior prediction using ML
- **Trend Analysis**: Emerging market trend detection
- **Product Innovation**: AI-driven product recommendations
- **Indian Market Focus**: Regional preference analysis with festival calendar
- **FMCG Integration**: REST API for company integration

## 📁 Architecture Overview

```
ConsumerAI/
├── include/                    # Header files
│   ├── data_ingestion/        # Data collection from multiple sources
│   ├── preprocessing/         # Data cleaning and feature extraction
│   ├── ml_models/            # Machine learning models
│   ├── trend_analysis/       # Trend detection and analysis
│   ├── recommendation/       # Product innovation recommendations
│   ├── consumer_preferences/  # Indian consumer preference database
│   ├── api/                  # FMCG company API interface
│   └── utils/                # Utilities (logging, config)
├── src/                      # Implementation files
├── tests/                    # Unit tests
├── data/                     # Sample data and models
├── config/                   # Configuration files
└── third_party/             # External dependencies
```

## 🚀 Quick Start

### Full-Stack Prerequisites

- Node.js 18+
- CMake 3.20+
- GCC 11+ or Clang 14+
- Required C++ libs: xgboost, onnxruntime, sqlite3, cpp-httplib, eigen3, nlohmann-json

### Quick Start (Full Stack)

```bash
# 1. Install frontend dependencies
npm install

# 2. Build C++ backend
npm run backend:build

# 3. Run both together
npm run start
```

### Frontend Only (Demo Mode, No C++ Needed)

```bash
npm install
npm run frontend:only
# Open http://localhost:5173
# App runs entirely on mock data
```

### Environment Variables

Copy `.env.example` to `.env.development` and fill in values:

```bash
cp .env.example .env.development
```

Edit `.env.development`:
```
VITE_API_URL=''
VITE_API_KEY=dev-key-forge-2024
```

## 🏗️ Legacy C++-Only Quick Start

### Prerequisites

- CMake 3.15+
- C++17 compiler (GCC 7+, Clang 5+, MSVC 2017+)
- OpenCV
- Eigen3

### Building

```bash
mkdir build && cd build
cmake ..
cmake --build .
```

### Running

```bash
.\bin\consumer_ai.exe
```

## 💡 Usage Example

```cpp
#include "api/FMCGAPI.h"

int main() {
    ConsumerAI::FMCGAPI api;
    api.initialize("config/config.ini");
    
    // Ingest data
    api.ingestData("data/consumers.csv", "csv");
    
    // Predict purchasing behavior
    auto predictions = api.predictPurchasingBehavior(consumerData);
    
    // Analyze trends
    auto trends = api.analyzeTrends(timeSeriesData);
    
    // Get recommendations
    auto recommendations = api.getRecommendations(preferences);
    
    // Get regional insights
    auto regionalProfile = api.getRegionalProfile("north");
    
    api.shutdown();
    return 0;
}
```

## 🌏 Indian Market Features

### Regional Analysis
- **North India**: Festive orientation, family-centric preferences
- **South India**: Quality focus, health-conscious consumers
- **East India**: Cultural tradition, value-seeking behavior
- **West India**: Modern lifestyle, brand awareness

### Festival Calendar Integration
- Diwali, Holi, Navratri, Pongal, Eid, Christmas
- Automatic seasonal adjustments
- Festival-specific product recommendations

### Demographic Segmentation
- Youth (18-30): Trend-focused, digital-first
- Middle-aged (31-50): Quality-focused, family-oriented
- Senior (51+): Trust-focused, traditional

## 📊 Core Modules

### Data Ingestion
- CSV, JSON, Database readers
- Data validation and cleaning
- Multi-source merging

### Preprocessing
- Missing value imputation
- Outlier detection
- Feature extraction and normalization

### ML Models
- Purchase Predictor (Logistic Regression)
- Random Forest
- Neural Network
- Time Series Forecaster (ARIMA, Exponential Smoothing)

### Trend Analysis
- Trend detection and classification
- Pattern detection (seasonal, cyclical)
- Festival impact analysis
- Regional trend comparison

### Recommendation Engine
- Trend-aligned product recommendations
- Innovation suggestions
- Market opportunity identification
- Indian market optimization

### Consumer Preferences
- Regional profiles for all Indian regions
- Demographic segmentation
- Cultural factor analysis
- Price sensitivity by region

## 📖 Documentation

- [Architecture Documentation](ARCHITECTURE.md) - Detailed system architecture
- [Usage Guide](USAGE_GUIDE.md) - Comprehensive usage examples

## 🧪 Testing

```bash
cd build
ctest
```

## ⚙️ Configuration

Edit `config/config.ini` to customize:
- Data sources
- Model parameters
- API settings
- Logging configuration
- Indian market settings

## 🔧 Dependencies

- CMake 3.15+
- C++17 compiler
- OpenCV (for data processing)
- Eigen3 (for linear algebra)
- nlohmann/json (recommended for JSON handling)

## 📝 License

MIT License

## 🤝 Contributing

Contributions are welcome! Please ensure all tests pass before submitting.

## 📧 Support

For issues and questions, please refer to the documentation files or check the logs in `logs/consumer_ai.log`.
