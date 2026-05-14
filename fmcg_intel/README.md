# FMCG Intel

> **FMCG Intelligence Platform** — demand forecasting, price-elasticity analysis, and anomaly detection for Fast-Moving Consumer Goods.

## Project Structure

```
fmcg_intel/
├── CMakeLists.txt          # Build configuration (C++17, -O2, -march=native)
├── include/fmcg_intel/     # Public headers
│   ├── core.h              # Umbrella include
│   ├── data_loader.h       # CSV / JSON ingestion + Eigen conversion
│   ├── analytics_engine.h  # Forecasting, elasticity, anomaly detection
│   ├── model_manager.h     # dlib model serialization
│   └── db_manager.h        # SQLite3 RAII wrapper
├── src/                    # Module source files
│   ├── data_loader.cpp
│   ├── analytics_engine.cpp
│   ├── model_manager.cpp
│   └── db_manager.cpp
├── api/                    # REST API server (cpp-httplib)
│   └── server.cpp
├── data/                   # Raw CSV / JSON input files
│   ├── sales.csv
│   └── sku_catalogue.json
├── models/                 # Serialized model files (.bin)
├── tests/                  # Google Test unit tests
│   └── test_core.cpp
└── scripts/                # Python preprocessing helpers
    └── preprocess.py
```

## Dependencies

| Library        | Purpose                     |
|----------------|-----------------------------|
| nlohmann_json  | JSON parsing                |
| libcurl        | HTTP client                 |
| Eigen3         | Linear algebra              |
| dlib           | Machine learning / models   |
| SQLite3        | Local database              |
| cpp-httplib    | REST API server             |
| Google Test    | Unit testing                |

## Build

```bash
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
cmake --build . -j$(nproc)
```

### Outputs
- `lib/libfmcg_core.so` — shared library
- `bin/fmcg_server`     — REST API executable
- `bin/fmcg_tests`      — unit test runner

## API Endpoints

| Method | Path              | Description              |
|--------|-------------------|--------------------------|
| GET    | `/api/health`     | Service health check     |
| GET    | `/api/forecast`   | Demand forecast (days=N) |
| GET    | `/api/anomalies`  | Sales anomaly detection  |
| GET    | `/api/elasticity` | Price elasticity values   |

## Run

```bash
./bin/fmcg_server 8080
```

## Test

```bash
cd build && ctest --output-on-failure
```
