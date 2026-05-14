#include &lt;gtest/gtest.h&gt;
#include &lt;Eigen/Dense&gt;
#include &lt;nlohmann/json.hpp&gt;
#include &lt;filesystem&gt;
#include &lt;fstream&gt;

#include "fmcg_intel/analytics_engine.h"
#include "fmcg_intel/data_loader.h"
#include "fmcg_intel/model_manager.h"
#include "fmcg_intel/config_manager.h"
#include "fmcg_intel/csv_ingester.h"
#include "fmcg_intel/review_ingester.h"
#include "fmcg_intel/india_context.h"

using namespace fmcg;

// --- IndiaContextLoader Tests -------------------------------------------------

TEST(IndiaContextLoaderTest, LoadsAllContextMapsUnderTwoSeconds) {
    IndiaContextLoader loader;
    loader.load_all("../data");

    EXPECT_EQ(loader.pincode_count(), 30u);
    EXPECT_EQ(loader.festival_count(), 15u);
    EXPECT_EQ(loader.climate_count(), 29u);
    EXPECT_EQ(loader.language_count(), 18u);

    const auto& stats = loader.stats();
    const double total_ms = stats.pincode_load_ms + stats.festival_load_ms +
                            stats.climate_load_ms + stats.language_load_ms;
    EXPECT_LT(total_ms, 2000.0);
}

TEST(IndiaContextLoaderTest, LooksUpTierByPincodeInCache) {
    IndiaContextLoader loader;
    loader.load_pincode_tiers("../data/pincode_tiers.csv");

    const auto* tier = loader.getTier("110001");
    ASSERT_NE(tier, nullptr);
    EXPECT_EQ(tier->state, "Delhi");
    EXPECT_EQ(tier->tier, "1");
    EXPECT_EQ(tier->urban_rural, "urban");

    EXPECT_EQ(loader.getTier("999999"), nullptr);
}

TEST(IndiaContextLoaderTest, FindsFestivalsInInclusiveDateWindow) {
    IndiaContextLoader loader;
    loader.load_festival_calendar("../data/festival_calendar.json");

    auto festivals = loader.getFestivalsInWindow("2025-10-01", "2025-10-20");
    ASSERT_EQ(festivals.size(), 3u);
    EXPECT_EQ(festivals[0]->name, "Durga Puja");
    EXPECT_EQ(festivals[1]->name, "Navratri");
    EXPECT_EQ(festivals[2]->name, "Diwali");
}

TEST(IndiaContextLoaderTest, LooksUpClimateZoneWithNormalizedState) {
    IndiaContextLoader loader;
    loader.load_climate_zones("../data/climate_zones.csv");

    EXPECT_EQ(loader.getClimateZone(" Tamil Nadu "), ClimateZone::Coastal);
    EXPECT_EQ(loader.getClimateZone("delhi"), ClimateZone::Dry);
    EXPECT_EQ(loader.getClimateZone("Atlantis"), ClimateZone::Unknown);
}

// ── AnalyticsEngine Tests ───────────────────────────────────────────────────

class AnalyticsEngineTest : public ::testing::Test {
protected:
    AnalyticsEngine engine;
};

TEST_F(AnalyticsEngineTest, ForecastReturnsCorrectHorizon) {
    Eigen::MatrixXd history(10, 3);
    for (int i = 0; i &lt; 10; ++i) {
        history(i, 0) = 100.0 + i * 10.0;
        history(i, 1) = 500.0 + i * 50.0;
        history(i, 2) = 5.0;
    }
    auto forecasts = engine.forecast_demand(history, 7);
    ASSERT_EQ(static_cast&lt;int&gt;(forecasts.size()), 7);
}

TEST_F(AnalyticsEngineTest, ForecastLinearTrendIsIncreasing) {
    Eigen::MatrixXd history(10, 3);
    for (int i = 0; i &lt; 10; ++i) {
        history(i, 0) = 100.0 + i * 10.0;
        history(i, 1) = 500.0 + i * 50.0;
        history(i, 2) = 5.0;
    }
    auto forecasts = engine.forecast_demand(history, 3);
    for (size_t i = 1; i &lt; forecasts.size(); ++i) {
        EXPECT_GT(forecasts[i].predicted_units, forecasts[i - 1].predicted_units);
    }
}

TEST_F(AnalyticsEngineTest, AnomalyDetectionFindsOutliers) {
    Eigen::VectorXd series(20);
    for (int i = 0; i &lt; 20; ++i) series(i) = 100.0;
    series(10) = 500.0;
    auto anomalies = engine.detect_anomalies(series, 2.0);
    ASSERT_FALSE(anomalies.empty());
    EXPECT_EQ(anomalies[0], 10);
}

TEST_F(AnalyticsEngineTest, ElasticityComputesNegative) {
    Eigen::MatrixXd pq(5, 2);
    pq &lt;&lt; 200, 10, 180, 12, 160, 14, 140, 16, 120, 18;
    auto elast = engine.compute_elasticity(pq);
    ASSERT_EQ(elast.size(), 4);
    for (int i = 0; i &lt; elast.size(); ++i) {
        EXPECT_LT(elast(i), 0.0);
    }
}

TEST_F(AnalyticsEngineTest, ToJsonContainsVersion) {
    auto j = engine.to_json();
    EXPECT_EQ(j["engine"], "AnalyticsEngine");
    EXPECT_TRUE(j.contains("version"));
}

// ── ModelManager Tests ──────────────────────────────────────────────────────

TEST(ModelManagerTest, PathForReturnsCorrectSuffix) {
    ModelManager mgr("./test_models_tmp");
    EXPECT_NE(mgr.path_for("demand_v1").find("demand_v1.bin"), std::string::npos);
}

TEST(ModelManagerTest, ExistsReturnsFalseForMissing) {
    ModelManager mgr("./test_models_tmp");
    EXPECT_FALSE(mgr.exists("nonexistent_model"));
}

// ── DataLoader Tests ────────────────────────────────────────────────────────

TEST(DataLoaderTest, ConstructorThrowsOnBadDir) {
    EXPECT_THROW(DataLoader("/this/path/does/not/exist"), std::runtime_error);
}

TEST(DataLoaderTest, ToMatrixDimensions) {
    std::filesystem::create_directories("./test_data_tmp");
    DataLoader loader("./test_data_tmp");
    std::vector&lt;SalesRecord&gt; records = {
        {"SKU001", "2025-01-01", 100, 500, 5.0, "North", "online"},
        {"SKU002", "2025-01-02", 200, 800, 4.0, "South", "retail"},
    };
    auto mat = loader.to_matrix(records);
    EXPECT_EQ(mat.rows(), 2);
    EXPECT_EQ(mat.cols(), 3);
    EXPECT_DOUBLE_EQ(mat(0, 0), 100.0);
}

// ═════════════════════════════════════════════════════════════════════════════
// ConfigManager Tests
// ═════════════════════════════════════════════════════════════════════════════

class ConfigManagerTest : public ::testing::Test {
protected:
    std::string test_config_path = "./test_config_tmp.json";

    void SetUp() override {
        // Write a temporary config file for each test
        nlohmann::json cfg = {
            {"db_path",                "../data/fmcg.db"},
            {"api_port",               9090},
            {"model_dir",              "../models"},
            {"data_dir",               "../data"},
            {"festival_calendar_path", "../data/festivals.csv"},
            {"tier_mapping_path",      "../data/tiers.json"},
            {"enabled",                true},
            {"threshold",              3.14f},
            {"tags",                   {"alpha", "beta", "gamma"}},
            {"counts",                 {1, 2, 3, 4, 5}},
            {"server", {
                {"host", "127.0.0.1"},
                {"port", 443},
                {"ssl",  {
                    {"enabled",   true},
                    {"cert_path", "/etc/ssl/cert.pem"}
                }}
            }}
        };

        std::ofstream f(test_config_path);
        f &lt;&lt; cfg.dump(2);
        f.close();

        ConfigManager::instance().load(test_config_path);
    }

    void TearDown() override {
        std::filesystem::remove(test_config_path);
    }
};

TEST_F(ConfigManagerTest, GetStringTopLevel) {
    auto& cfg = ConfigManager::instance();
    EXPECT_EQ(cfg.getString("db_path"), "../data/fmcg.db");
    EXPECT_EQ(cfg.getString("model_dir"), "../models");
}

TEST_F(ConfigManagerTest, GetStringNested) {
    auto& cfg = ConfigManager::instance();
    EXPECT_EQ(cfg.getString("server.host"), "127.0.0.1");
    EXPECT_EQ(cfg.getString("server.ssl.cert_path"), "/etc/ssl/cert.pem");
}

TEST_F(ConfigManagerTest, GetStringDefault) {
    auto& cfg = ConfigManager::instance();
    EXPECT_EQ(cfg.getString("nonexistent", "fallback"), "fallback");
}

TEST_F(ConfigManagerTest, GetInt) {
    auto& cfg = ConfigManager::instance();
    EXPECT_EQ(cfg.getInt("api_port"), 9090);
    EXPECT_EQ(cfg.getInt("server.port"), 443);
}

TEST_F(ConfigManagerTest, GetIntDefault) {
    auto& cfg = ConfigManager::instance();
    EXPECT_EQ(cfg.getInt("missing_key", 42), 42);
}

TEST_F(ConfigManagerTest, GetBool) {
    auto& cfg = ConfigManager::instance();
    EXPECT_TRUE(cfg.getBool("enabled"));
    EXPECT_TRUE(cfg.getBool("server.ssl.enabled"));
}

TEST_F(ConfigManagerTest, GetBoolDefault) {
    auto& cfg = ConfigManager::instance();
    EXPECT_FALSE(cfg.getBool("no_such_bool", false));
}

TEST_F(ConfigManagerTest, GetFloat) {
    auto& cfg = ConfigManager::instance();
    EXPECT_NEAR(cfg.getFloat("threshold"), 3.14f, 0.01f);
}

TEST_F(ConfigManagerTest, GetDouble) {
    auto& cfg = ConfigManager::instance();
    EXPECT_NEAR(cfg.getDouble("threshold"), 3.14, 0.01);
}

TEST_F(ConfigManagerTest, GetVectorString) {
    auto& cfg = ConfigManager::instance();
    auto tags = cfg.getVector&lt;std::string&gt;("tags");
    ASSERT_EQ(tags.size(), 3u);
    EXPECT_EQ(tags[0], "alpha");
    EXPECT_EQ(tags[2], "gamma");
}

TEST_F(ConfigManagerTest, GetVectorInt) {
    auto& cfg = ConfigManager::instance();
    auto counts = cfg.getVector&lt;int&gt;("counts");
    ASSERT_EQ(counts.size(), 5u);
    EXPECT_EQ(counts[0], 1);
    EXPECT_EQ(counts[4], 5);
}

TEST_F(ConfigManagerTest, GetVectorMissingKey) {
    auto& cfg = ConfigManager::instance();
    auto empty = cfg.getVector&lt;int&gt;("no_such_array");
    EXPECT_TRUE(empty.empty());
}

TEST_F(ConfigManagerTest, HasKey) {
    auto& cfg = ConfigManager::instance();
    EXPECT_TRUE(cfg.has("db_path"));
    EXPECT_TRUE(cfg.has("server.ssl.enabled"));
    EXPECT_FALSE(cfg.has("does.not.exist"));
}

TEST_F(ConfigManagerTest, GetRawJson) {
    auto& cfg = ConfigManager::instance();
    auto server = cfg.get("server");
    EXPECT_TRUE(server.is_object());
    EXPECT_EQ(server["host"], "127.0.0.1");
}

TEST_F(ConfigManagerTest, GetThrowsOnMissingKey) {
    auto& cfg = ConfigManager::instance();
    EXPECT_THROW(cfg.get("no.such.key"), ConfigError);
}

TEST_F(ConfigManagerTest, SnapshotReturnsFullTree) {
    auto& cfg = ConfigManager::instance();
    auto snap = cfg.snapshot();
    EXPECT_TRUE(snap.contains("db_path"));
    EXPECT_TRUE(snap.contains("server"));
}

TEST_F(ConfigManagerTest, LoadThrowsOnBadFile) {
    auto& cfg = ConfigManager::instance();
    EXPECT_THROW(cfg.load("/nonexistent/config.json"), ConfigError);
}

TEST_F(ConfigManagerTest, ReloadPreservesConfigOnFailure) {
    auto& cfg = ConfigManager::instance();
    std::string original_db = cfg.getString("db_path");

    // Corrupt the file, then reload — should keep old config
    std::ofstream f(test_config_path);
    f &lt;&lt; "NOT VALID JSON {{{";
    f.close();

    cfg.reload();
    cfg.apply_pending_reload();

    // Original config should still be intact
    EXPECT_EQ(cfg.getString("db_path"), original_db);
}

TEST_F(ConfigManagerTest, ConfigPath) {
    auto& cfg = ConfigManager::instance();
    EXPECT_EQ(cfg.config_path(), test_config_path);
}

TEST_F(ConfigManagerTest, DeeplyNestedDotNotation) {
    auto& cfg = ConfigManager::instance();
    // Three-level nesting: server.ssl.cert_path
    EXPECT_EQ(cfg.getString("server.ssl.cert_path"), "/etc/ssl/cert.pem");
    EXPECT_TRUE(cfg.getBool("server.ssl.enabled"));
}

// ═════════════════════════════════════════════════════════════════════════════
// CSVIngester Tests
// ═════════════════════════════════════════════════════════════════════════════

// ── Date Validation ─────────────────────────────────────────────────────────

TEST(CSVIngesterValidation, ValidDateAccepted) {
    EXPECT_TRUE(CSVIngester::validate_date("2025-01-15"));
    EXPECT_TRUE(CSVIngester::validate_date("2000-12-31"));
    EXPECT_TRUE(CSVIngester::validate_date("1999-06-01"));
}

TEST(CSVIngesterValidation, LeapYearFeb29Accepted) {
    EXPECT_TRUE(CSVIngester::validate_date("2024-02-29"));  // leap year
    EXPECT_TRUE(CSVIngester::validate_date("2000-02-29"));  // divisible by 400
}

TEST(CSVIngesterValidation, NonLeapYearFeb29Rejected) {
    EXPECT_FALSE(CSVIngester::validate_date("2023-02-29")); // not a leap year
    EXPECT_FALSE(CSVIngester::validate_date("1900-02-29")); // divisible by 100 but not 400
}

TEST(CSVIngesterValidation, InvalidMonthRejected) {
    EXPECT_FALSE(CSVIngester::validate_date("2025-00-15")); // month 0
    EXPECT_FALSE(CSVIngester::validate_date("2025-13-15")); // month 13
}

TEST(CSVIngesterValidation, InvalidDayRejected) {
    EXPECT_FALSE(CSVIngester::validate_date("2025-01-00")); // day 0
    EXPECT_FALSE(CSVIngester::validate_date("2025-01-32")); // day 32
    EXPECT_FALSE(CSVIngester::validate_date("2025-04-31")); // April has 30 days
}

TEST(CSVIngesterValidation, MalformedDateRejected) {
    EXPECT_FALSE(CSVIngester::validate_date("not-a-date"));
    EXPECT_FALSE(CSVIngester::validate_date("2025/01/15"));  // wrong separators
    EXPECT_FALSE(CSVIngester::validate_date("25-01-15"));    // short year
    EXPECT_FALSE(CSVIngester::validate_date(""));
    EXPECT_FALSE(CSVIngester::validate_date("2025-1-5"));    // no zero-padding
}

// ── Tier Parsing ────────────────────────────────────────────────────────────

TEST(CSVIngesterValidation, ValidTiersParsed) {
    Tier t;
    EXPECT_TRUE(parse_tier("1", t));     EXPECT_EQ(t, Tier::T1);
    EXPECT_TRUE(parse_tier("2", t));     EXPECT_EQ(t, Tier::T2);
    EXPECT_TRUE(parse_tier("3", t));     EXPECT_EQ(t, Tier::T3);
    EXPECT_TRUE(parse_tier("rural", t)); EXPECT_EQ(t, Tier::Rural);
    EXPECT_TRUE(parse_tier("Rural", t)); EXPECT_EQ(t, Tier::Rural);
}

TEST(CSVIngesterValidation, InvalidTierRejected) {
    Tier t;
    EXPECT_FALSE(parse_tier("4", t));
    EXPECT_FALSE(parse_tier("0", t));
    EXPECT_FALSE(parse_tier("urban", t));
    EXPECT_FALSE(parse_tier("", t));
}

// ── Numeric Parsing ─────────────────────────────────────────────────────────

TEST(CSVIngesterValidation, ParseDoubleValid) {
    double v;
    EXPECT_TRUE(CSVIngester::parse_double("3.14", v));
    EXPECT_NEAR(v, 3.14, 0.001);

    EXPECT_TRUE(CSVIngester::parse_double("-42.5", v));
    EXPECT_NEAR(v, -42.5, 0.001);

    EXPECT_TRUE(CSVIngester::parse_double("100", v));
    EXPECT_NEAR(v, 100.0, 0.001);

    EXPECT_TRUE(CSVIngester::parse_double("0", v));
    EXPECT_NEAR(v, 0.0, 0.001);
}

TEST(CSVIngesterValidation, ParseDoubleInvalid) {
    double v;
    EXPECT_FALSE(CSVIngester::parse_double("", v));
    EXPECT_FALSE(CSVIngester::parse_double("abc", v));
    EXPECT_FALSE(CSVIngester::parse_double("12.3.4", v));
    EXPECT_FALSE(CSVIngester::parse_double("-", v));
}

TEST(CSVIngesterValidation, ParseNonnegDoubleRejectsNegative) {
    double v;
    EXPECT_FALSE(CSVIngester::parse_nonneg_double("-1", v));
    EXPECT_FALSE(CSVIngester::parse_nonneg_double("-0.5", v));
    EXPECT_TRUE(CSVIngester::parse_nonneg_double("0", v));
    EXPECT_TRUE(CSVIngester::parse_nonneg_double("99.9", v));
}

// ── Full Ingestion ──────────────────────────────────────────────────────────

class CSVIngesterTest : public ::testing::Test {
protected:
    std::string valid_csv_path   = "./test_ingester_valid.csv";
    std::string mixed_csv_path   = "./test_ingester_mixed.csv";
    std::string error_log_path   = "./test_ingester_errors.log";
    CSVIngester ingester;

    void SetUp() override {
        // Valid CSV — 5 rows, all correct
        std::ofstream f1(valid_csv_path);
        f1 << "date,sku_id,region_code,tier,units_sold,price,channel\n"
           << "2025-01-01,SKU001,NCR,1,120,5.00,online\n"
           << "2025-01-02,SKU002,MUM,2,200,6.50,retail\n"
           << "2025-01-03,SKU003,BLR,3,80,4.00,online\n"
           << "2025-01-04,SKU004,DEL,rural,300,3.25,wholesale\n"
           << "2025-01-05,SKU005,CHE,1,0,7.99,online\n";  // 0 units = valid
        f1.close();

        // Mixed CSV — 3 valid, 3 invalid
        std::ofstream f2(mixed_csv_path);
        f2 << "date,sku_id,region_code,tier,units_sold,price,channel\n"
           << "2025-01-01,SKU001,NCR,1,120,5.00,online\n"       // valid
           << "2025-13-01,SKU002,MUM,2,200,6.00,retail\n"       // bad month
           << "2025-01-02,SKU003,BLR,5,80,4.00,online\n"        // bad tier
           << "2025-01-03,SKU004,DEL,rural,300,3.25,wholesale\n" // valid
           << "2025-01-04,SKU005,CHE,1,-10,7.99,online\n"       // negative units
           << "2025-01-05,SKU006,HYD,3,50,2.00,retail\n";       // valid
        f2.close();
    }

    void TearDown() override {
        std::filesystem::remove(valid_csv_path);
        std::filesystem::remove(mixed_csv_path);
        std::filesystem::remove(error_log_path);
    }
};

TEST_F(CSVIngesterTest, IngestsAllValidRows) {
    auto result = ingester.ingest(valid_csv_path);
    EXPECT_EQ(result.rows.size(), 5u);
    EXPECT_TRUE(result.errors.empty());
}

TEST_F(CSVIngesterTest, ParsesFieldsCorrectly) {
    auto result = ingester.ingest(valid_csv_path);
    ASSERT_GE(result.rows.size(), 1u);

    const auto& row = result.rows[0];
    EXPECT_STREQ(row.date,        "2025-01-01");
    EXPECT_STREQ(row.sku_id,      "SKU001");
    EXPECT_STREQ(row.region_code, "NCR");
    EXPECT_EQ(row.tier,           Tier::T1);
    EXPECT_DOUBLE_EQ(row.units_sold, 120.0);
    EXPECT_DOUBLE_EQ(row.price,      5.00);
    EXPECT_STREQ(row.channel,     "online");
}

TEST_F(CSVIngesterTest, RuralTierParsed) {
    auto result = ingester.ingest(valid_csv_path);
    ASSERT_GE(result.rows.size(), 4u);
    EXPECT_EQ(result.rows[3].tier, Tier::Rural);
}

TEST_F(CSVIngesterTest, ZeroUnitsIsValid) {
    auto result = ingester.ingest(valid_csv_path);
    ASSERT_EQ(result.rows.size(), 5u);
    EXPECT_DOUBLE_EQ(result.rows[4].units_sold, 0.0);
}

TEST_F(CSVIngesterTest, MixedFileReportsErrors) {
    auto result = ingester.ingest(mixed_csv_path, error_log_path);
    EXPECT_EQ(result.rows.size(),   3u); // 3 valid
    EXPECT_EQ(result.errors.size(), 3u); // 3 invalid
}

TEST_F(CSVIngesterTest, ErrorsHaveCorrectRowNumbers) {
    auto result = ingester.ingest(mixed_csv_path);
    // Header=row1, data starts at row2.
    // Errors should be on rows 3 (bad month), 4 (bad tier), 6 (negative units)
    ASSERT_EQ(result.errors.size(), 3u);
    EXPECT_EQ(result.errors[0].row, 3u);
    EXPECT_EQ(result.errors[1].row, 4u);
    EXPECT_EQ(result.errors[2].row, 6u);
}

TEST_F(CSVIngesterTest, ErrorLogFileWritten) {
    ingester.ingest(mixed_csv_path, error_log_path);
    EXPECT_TRUE(std::filesystem::exists(error_log_path));

    std::ifstream log(error_log_path);
    std::string content((std::istreambuf_iterator<char>(log)),
                         std::istreambuf_iterator<char>());
    EXPECT_NE(content.find("Row 3"), std::string::npos);
    EXPECT_NE(content.find("Row 4"), std::string::npos);
    EXPECT_NE(content.find("Row 6"), std::string::npos);
}

TEST_F(CSVIngesterTest, NonexistentFileReturnsError) {
    auto result = ingester.ingest("/no/such/file.csv");
    EXPECT_TRUE(result.rows.empty());
    EXPECT_FALSE(result.errors.empty());
}

TEST_F(CSVIngesterTest, ThroughputStatsFilled) {
    auto result = ingester.ingest(valid_csv_path);
    EXPECT_GT(result.elapsed_seconds, 0.0);
    EXPECT_GT(result.rows_per_second, 0.0);
    EXPECT_EQ(result.total_lines, 6u); // header + 5 data rows
}

// ═════════════════════════════════════════════════════════════════════════════
// ReviewIngester Tests
// ═════════════════════════════════════════════════════════════════════════════

// ── Text Processing ─────────────────────────────────────────────────────────

TEST(ReviewIngesterText, CleanTextLowercases) {
    auto result = ReviewIngester::clean_text("Hello WORLD");
    EXPECT_EQ(result, "hello world");
}

TEST(ReviewIngesterText, CleanTextRemovesPunctuation) {
    auto result = ReviewIngester::clean_text("Great product! Best ever... #1");
    EXPECT_EQ(result, "great product best ever 1");
}

TEST(ReviewIngesterText, CleanTextCollapsesSpaces) {
    auto result = ReviewIngester::clean_text("too   many    spaces");
    EXPECT_EQ(result, "too many spaces");
}

TEST(ReviewIngesterText, CleanTextEmptyString) {
    EXPECT_EQ(ReviewIngester::clean_text(""), "");
}

TEST(ReviewIngesterText, NormalizeUnicodePassthrough) {
    // ASCII text should pass through unchanged
    auto result = ReviewIngester::normalize_unicode("simple ascii text");
    EXPECT_EQ(result, "simple ascii text");
}

TEST(ReviewIngesterText, NormalizeUnicodeEmpty) {
    EXPECT_EQ(ReviewIngester::normalize_unicode(""), "");
}

// ── Source Parsing ──────────────────────────────────────────────────────────

TEST(ReviewIngesterSource, ValidSources) {
    EXPECT_EQ(ReviewIngester::parse_source("amazon"),    ReviewSource::Amazon);
    EXPECT_EQ(ReviewIngester::parse_source("flipkart"),  ReviewSource::Flipkart);
    EXPECT_EQ(ReviewIngester::parse_source("bigbasket"), ReviewSource::BigBasket);
    EXPECT_EQ(ReviewIngester::parse_source("Amazon"),    ReviewSource::Amazon);
}

TEST(ReviewIngesterSource, InvalidSource) {
    EXPECT_EQ(ReviewIngester::parse_source("ebay"),    ReviewSource::Unknown);
    EXPECT_EQ(ReviewIngester::parse_source(""),        ReviewSource::Unknown);
}

// ── Record Validation ───────────────────────────────────────────────────────

TEST(ReviewIngesterValidation, ValidRecordPasses) {
    nlohmann::json j = {
        {"review_id", "R1"}, {"product_id", "P1"},
        {"rating", 4.0}, {"text", "good stuff"},
        {"source", "amazon"}, {"timestamp", "2025-01-01T00:00:00Z"}
    };
    std::string err;
    EXPECT_TRUE(ReviewIngester::validate_record(j, err));
}

TEST(ReviewIngesterValidation, MissingFieldFails) {
    nlohmann::json j = {
        {"review_id", "R1"}, {"product_id", "P1"},
        {"rating", 4.0}
        // missing text, source, timestamp
    };
    std::string err;
    EXPECT_FALSE(ReviewIngester::validate_record(j, err));
    EXPECT_NE(err.find("missing"), std::string::npos);
}

TEST(ReviewIngesterValidation, RatingOutOfRangeFails) {
    nlohmann::json j = {
        {"review_id", "R1"}, {"product_id", "P1"},
        {"rating", 7.0}, {"text", "too high"},
        {"source", "amazon"}, {"timestamp", "2025-01-01T00:00:00Z"}
    };
    std::string err;
    EXPECT_FALSE(ReviewIngester::validate_record(j, err));
    EXPECT_NE(err.find("range"), std::string::npos);
}

TEST(ReviewIngesterValidation, EmptyTextFails) {
    nlohmann::json j = {
        {"review_id", "R1"}, {"product_id", "P1"},
        {"rating", 3.0}, {"text", ""},
        {"source", "flipkart"}, {"timestamp", "2025-01-01T00:00:00Z"}
    };
    std::string err;
    EXPECT_FALSE(ReviewIngester::validate_record(j, err));
}

TEST(ReviewIngesterValidation, UnknownSourceFails) {
    nlohmann::json j = {
        {"review_id", "R1"}, {"product_id", "P1"},
        {"rating", 3.0}, {"text", "some text"},
        {"source", "ebay"}, {"timestamp", "2025-01-01T00:00:00Z"}
    };
    std::string err;
    EXPECT_FALSE(ReviewIngester::validate_record(j, err));
    EXPECT_NE(err.find("unknown source"), std::string::npos);
}

// ── Language Detection ──────────────────────────────────────────────────────

TEST(ReviewIngesterLanguage, DetectsEnglish) {
    TrigramDetector det;
    auto lang = det.detect("This is a really good product and I love it");
    EXPECT_EQ(lang, Language::English);
}

TEST(ReviewIngesterLanguage, DetectsHindiByScript) {
    TrigramDetector det;
    // "यह उत्पाद बहुत अच्छा है" (This product is very good)
    auto lang = det.detect("\xe0\xa4\xaf\xe0\xa4\xb9 \xe0\xa4\x89\xe0\xa4\xa4\xe0\xa5\x8d\xe0\xa4\xaa\xe0\xa4\xbe\xe0\xa4\xa6 \xe0\xa4\xac\xe0\xa4\xb9\xe0\xa5\x81\xe0\xa4\xa4 \xe0\xa4\x85\xe0\xa4\x9a\xe0\xa5\x8d\xe0\xa4\x9b\xe0\xa4\xbe \xe0\xa4\xb9\xe0\xa5\x88");
    EXPECT_EQ(lang, Language::Hindi);
}

TEST(ReviewIngesterLanguage, DetectsTamilByScript) {
    TrigramDetector det;
    // "இது நல்ல பொருள்" (This is a good product)
    auto lang = det.detect("\xe0\xae\x87\xe0\xae\xa4\xe0\xaf\x81 \xe0\xae\xa8\xe0\xae\xb2\xe0\xaf\x8d\xe0\xae\xb2 \xe0\xae\xaa\xe0\xaf\x8a\xe0\xae\xb0\xe0\xaf\x81\xe0\xae\xb3\xe0\xaf\x8d");
    EXPECT_EQ(lang, Language::Tamil);
}

TEST(ReviewIngesterLanguage, EmptyTextReturnsUnknown) {
    TrigramDetector det;
    EXPECT_EQ(det.detect(""), Language::Unknown);
}

TEST(ReviewIngesterLanguage, EnumRoundTrip) {
    EXPECT_EQ(language_to_string(Language::Hindi), std::string("hindi"));
    EXPECT_EQ(language_from_string("hindi"), Language::Hindi);
    EXPECT_EQ(language_from_string("en"), Language::English);
    EXPECT_EQ(language_from_string("gibberish"), Language::Unknown);
}

// ── Full Directory Ingestion ────────────────────────────────────────────────

class ReviewIngesterTest : public ::testing::Test {
protected:
    std::string test_dir = "./test_reviews_tmp";
    std::string log_path = "./test_reviews_tmp/errors.log";

    void SetUp() override {
        std::filesystem::create_directories(test_dir);

        // File 1: array of 2 valid records
        nlohmann::json arr = nlohmann::json::array({
            {{"review_id", "R1"}, {"product_id", "P1"}, {"rating", 4.5},
             {"text", "Great product with excellent quality"},
             {"source", "amazon"}, {"timestamp", "2025-01-01T00:00:00Z"}},
            {{"review_id", "R2"}, {"product_id", "P2"}, {"rating", 2.0},
             {"text", "Not worth the price at all"},
             {"source", "flipkart"}, {"timestamp", "2025-01-02T00:00:00Z"}}
        });
        std::ofstream f1(test_dir + "/batch_a.json");
        f1 << arr.dump(2);
        f1.close();

        // File 2: wrapper object with 1 valid + 1 invalid (missing text)
        nlohmann::json wrapped = {
            {"reviews", nlohmann::json::array({
                {{"review_id", "R3"}, {"product_id", "P3"}, {"rating", 5.0},
                 {"text", "Absolutely wonderful product"}, {"source", "bigbasket"},
                 {"timestamp", "2025-01-03T00:00:00Z"}},
                {{"review_id", "R4"}, {"product_id", "P4"}, {"rating", 3.0},
                 {"source", "amazon"}, {"timestamp", "2025-01-04T00:00:00Z"}}
                 // missing "text" field
            })}
        };
        std::ofstream f2(test_dir + "/batch_b.json");
        f2 << wrapped.dump(2);
        f2.close();
    }

    void TearDown() override {
        std::filesystem::remove_all(test_dir);
    }
};

TEST_F(ReviewIngesterTest, IngestsValidRecords) {
    ReviewIngester ingester;
    auto result = ingester.ingest(test_dir);
    EXPECT_EQ(result.records.size(), 3u);     // R1, R2, R3 valid
    EXPECT_EQ(result.records_skipped, 1u);     // R4 invalid
    EXPECT_EQ(result.files_processed, 2u);
}

TEST_F(ReviewIngesterTest, RecordFieldsParsedCorrectly) {
    ReviewIngester ingester;
    auto result = ingester.ingest(test_dir);
    ASSERT_GE(result.records.size(), 1u);

    const auto& r = result.records[0];
    EXPECT_EQ(r.review_id, "R1");
    EXPECT_EQ(r.product_id, "P1");
    EXPECT_DOUBLE_EQ(r.rating, 4.5);
    EXPECT_EQ(r.source, ReviewSource::Amazon);
    EXPECT_FALSE(r.clean_text.empty());
    EXPECT_FALSE(r.text.empty());
}

TEST_F(ReviewIngesterTest, CleanTextIsLowercased) {
    ReviewIngester ingester;
    auto result = ingester.ingest(test_dir);
    for (const auto& r : result.records) {
        // clean_text should have no uppercase ASCII
        for (char c : r.clean_text) {
            if (c >= 'A' && c <= 'Z') {
                FAIL() << "clean_text contains uppercase: " << r.clean_text;
            }
        }
    }
}

TEST_F(ReviewIngesterTest, ErrorLogWritten) {
    ReviewIngester ingester;
    ingester.ingest(test_dir, log_path);
    EXPECT_TRUE(std::filesystem::exists(log_path));

    std::ifstream log(log_path);
    std::string content((std::istreambuf_iterator<char>(log)),
                         std::istreambuf_iterator<char>());
    EXPECT_NE(content.find("skipped"), std::string::npos);
}

TEST_F(ReviewIngesterTest, NonexistentDirReturnsWarning) {
    ReviewIngester ingester;
    auto result = ingester.ingest("/no/such/directory");
    EXPECT_TRUE(result.records.empty());
    EXPECT_FALSE(result.warnings.empty());
}
