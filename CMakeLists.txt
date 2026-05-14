cmake_minimum_required(VERSION 3.15)
project(ConsumerAI VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Set output directories
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

# Include directories
include_directories(${PROJECT_SOURCE_DIR}/include)
include_directories(${PROJECT_SOURCE_DIR}/include/persistence)
include_directories(${PROJECT_SOURCE_DIR}/include/pricing)
include_directories(${PROJECT_SOURCE_DIR}/include/benchmarking)
include_directories(${PROJECT_SOURCE_DIR}/third_party)

# Find required packages
find_package(OpenCV REQUIRED)
find_package(Eigen3 REQUIRED)
find_package(xgboost REQUIRED)
find_package(SQLite3 REQUIRED)
find_package(CURL REQUIRED)

# Fetch cpp-httplib (header-only library)
include(FetchContent)
FetchContent_Declare(
    cpp-httplib
    GIT_REPOSITORY https://github.com/yhirose/cpp-httplib.git
    GIT_TAG v0.15.3
)
FetchContent_MakeAvailable(cpp-httplib)

# Fetch nlohmann/json (header-only library)
FetchContent_Declare(
    nlohmann_json
    GIT_REPOSITORY https://github.com/nlohmann/json.git
    GIT_TAG v3.11.3
)
FetchContent_MakeAvailable(nlohmann_json)

# Fetch Google Test
FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG v1.14.0
)
FetchContent_MakeAvailable(googletest)

# Source files
set(SOURCES
    src/main.cpp
    src/data_ingestion/DataIngestion.cpp
    src/data_ingestion/CSVReader.cpp
    src/data_ingestion/JSONReader.cpp
    src/data_ingestion/DatabaseConnector.cpp
    src/preprocessing/DataPreprocessor.cpp
    src/preprocessing/DataCleaner.cpp
    src/preprocessing/FeatureExtractor.cpp
    src/preprocessing/SalesFeatureExtractor.cpp
    src/preprocessing/TextFeatureExtractor.cpp
    src/ml_models/PurchasePredictor.cpp
    src/ml_models/RandomForest.cpp
    src/ml_models/NeuralNetwork.cpp
    src/ml_models/TimeSeriesForecaster.cpp
    src/ml_models/XGBoostWrapper.cpp
    src/ml_models/KMeansSegmenter.cpp
    src/trend_analysis/TrendAnalyzer.cpp
    src/trend_analysis/PatternDetector.cpp
    src/trend_analysis/SeasonalityAnalyzer.cpp
    src/trend_analysis/TrendDetector.cpp
    src/trend_analysis/FestivalBooster.cpp
    src/recommendation/RecommendationEngine.cpp
    src/recommendation/ProductInnovator.cpp
    src/recommendation/InnovationEngine.cpp
    src/consumer_preferences/IndianPreferences.cpp
    src/consumer_preferences/RegionalAnalyzer.cpp
    src/api/FMCGAPI.cpp
    src/api/RestAPIServer.cpp
    src/utils/Logger.cpp
    src/utils/ConfigManager.cpp
    src/utils/JSONSerializer.cpp
    src/persistence/SQLiteStore.cpp
    src/pricing/SachetPricingModel.cpp
    src/benchmarking/BenchmarkRunner.cpp
)

# Create executable
add_executable(consumer_ai ${SOURCES})

# Link libraries
target_link_libraries(consumer_ai
    ${OpenCV_LIBS}
    Eigen3::Eigen
    xgboost
    SQLite3::SQLite3
    cpp-httplib::httplib
    nlohmann_json::nlohmann_json
)

# Create benchmark executable (uses benchmarks/main.cpp instead of src/main.cpp)
set(BENCHMARK_SOURCES ${SOURCES})
list(REMOVE_ITEM BENCHMARK_SOURCES "src/main.cpp")
list(APPEND BENCHMARK_SOURCES "benchmarks/main.cpp")

add_executable(benchmarks ${BENCHMARK_SOURCES})

target_link_libraries(benchmarks
    ${OpenCV_LIBS}
    Eigen3::Eigen
    xgboost
    SQLite3::SQLite3
    cpp-httplib::httplib
    nlohmann_json::nlohmann_json
    CURL::libcurl
)

if(MSVC)
    target_compile_options(benchmarks PRIVATE /W4 /O2)
else()
    target_compile_options(benchmarks PRIVATE -Wall -Wextra -O3)
endif()

# Compiler flags
if(MSVC)
    target_compile_options(consumer_ai PRIVATE /W4 /O2)
else()
    target_compile_options(consumer_ai PRIVATE -Wall -Wextra -O3)
endif()

# Enable testing
enable_testing()
add_subdirectory(tests)
