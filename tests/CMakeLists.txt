cmake_minimum_required(VERSION 3.15)

# Enable testing
enable_testing()

# Test executable
add_executable(tests
    test_main.cpp
    test_data_ingestion.cpp
    test_preprocessing.cpp
    test_ml_models.cpp
    test_trend_analysis.cpp
    test_recommendation.cpp
    test_trend_detector.cpp
    test_innovation_engine.cpp
    test_rest_api.cpp
)

# Google Test executable for JSONSerializer
add_executable(test_json_serializer
    test_json_serializer_gtest.cpp
)

target_link_libraries(test_json_serializer
    consumer_ai
    GTest::gtest
    GTest::gtest_main
    nlohmann_json::nlohmann_json
)

# Google Test executable for SQLiteStore
add_executable(test_sqlite_store
    test_sqlite_store_gtest.cpp
)

target_link_libraries(test_sqlite_store
    consumer_ai
    GTest::gtest
    GTest::gtest_main
    SQLite3::SQLite3
)

# Google Test executable for FestivalBooster
add_executable(test_festival_booster
    test_festival_booster_gtest.cpp
)

target_link_libraries(test_festival_booster
    consumer_ai
    GTest::gtest
    GTest::gtest_main
    nlohmann_json::nlohmann_json
)

# Google Test executable for SachetPricingModel
add_executable(test_sachet_pricing
    test_sachet_pricing_gtest.cpp
)

target_link_libraries(test_sachet_pricing
    consumer_ai
    GTest::gtest
    GTest::gtest_main
)

# Google Test executable for CSVIngester
add_executable(test_csv_ingester
    test_csv_ingester_gtest.cpp
)

target_link_libraries(test_csv_ingester
    consumer_ai
    GTest::gtest
    GTest::gtest_main
)

# Google Test executable for FeatureExtractor
add_executable(test_feature_extractor
    test_feature_extractor_gtest.cpp
)

target_link_libraries(test_feature_extractor
    consumer_ai
    GTest::gtest
    GTest::gtest_main
)

# Google Test executable for KMeansSegmenter
add_executable(test_kmeans_segmenter
    test_kmeans_segmenter_gtest.cpp
)

target_link_libraries(test_kmeans_segmenter
    consumer_ai
    GTest::gtest
    GTest::gtest_main
)

# Google Test executable for TrendDetector Spike
add_executable(test_trend_detector_spike
    test_trend_detector_spike_gtest.cpp
)

target_link_libraries(test_trend_detector_spike
    consumer_ai
    GTest::gtest
    GTest::gtest_main
    SQLite3::SQLite3
)

# Google Test executable for JSONSerializer Unicode
add_executable(test_json_serializer_unicode
    test_json_serializer_unicode_gtest.cpp
)

target_link_libraries(test_json_serializer_unicode
    consumer_ai
    GTest::gtest
    GTest::gtest_main
    nlohmann_json::nlohmann_json
)

target_link_libraries(tests
    consumer_ai
    ${OpenCV_LIBS}
    Eigen3::Eigen
    SQLite3::SQLite3
    cpp-httplib::httplib
)

# Add tests
add_test(NAME DataIngestionTest COMMAND tests)
add_test(NAME PreprocessingTest COMMAND tests)
add_test(NAME MLModelsTest COMMAND tests)
add_test(NAME TrendAnalysisTest COMMAND tests)
add_test(NAME RecommendationTest COMMAND tests)
add_test(NAME TrendDetectorTest COMMAND tests)
add_test(NAME InnovationEngineTest COMMAND tests)
add_test(NAME RestAPITest COMMAND tests)
add_test(NAME JSONSerializerTest COMMAND test_json_serializer)
add_test(NAME SQLiteStoreTest COMMAND test_sqlite_store)
add_test(NAME FestivalBoosterTest COMMAND test_festival_booster)
add_test(NAME SachetPricingModelTest COMMAND test_sachet_pricing)
add_test(NAME CSVIngesterTest COMMAND test_csv_ingester)
add_test(NAME FeatureExtractorTest COMMAND test_feature_extractor)
add_test(NAME KMeansSegmenterTest COMMAND test_kmeans_segmenter)
add_test(NAME TrendDetectorSpikeTest COMMAND test_trend_detector_spike)
add_test(NAME JSONSerializerUnicodeTest COMMAND test_json_serializer_unicode)
