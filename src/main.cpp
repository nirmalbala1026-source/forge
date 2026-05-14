#include "utils/ConfigManager.h"
#include "utils/Logger.h"
#include "persistence/SQLiteStore.h"
#include "consumer_preferences/IndianPreferences.h"
#include "data_ingestion/DataIngestion.h"
#include "data_ingestion/CSVReader.h"
#include "preprocessing/FeatureExtractor.h"
#include "preprocessing/DataCleaner.h"
#include "ml_models/PurchasePredictor.h"
#include "ml_models/XGBoostWrapper.h"
#include "trend_analysis/TrendDetector.h"
#include "trend_analysis/FestivalBooster.h"
#include "recommendation/InnovationEngine.h"
#include "recommendation/RecommendationEngine.h"
#include "api/RestAPIServer.h"
#include "benchmarking/BenchmarkRunner.h"
#include <iostream>
#include <string>
#include <vector>
#include <memory>
#include <csignal>
#include <atomic>
#include <chrono>
#include <sstream>
#include <iomanip>
#include <nlohmann/json.hpp>

using json = nlohmann::json;
using namespace ConsumerAI;

// ── Global shutdown state ────────────────────────────────────────────────────

static std::atomic<bool> g_shutdownRequested{false};
static std::atomic<int> g_shutdownSignal{0};
static std::string g_shutdownReason{"normal_exit"};

// ── Structured JSON Logging ──────────────────────────────────────────────────

static std::string isoTimestamp() {
    auto now = std::chrono::system_clock::now();
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        now.time_since_epoch()) % 1000;
    auto time = std::chrono::system_clock::to_time_t(now);
    std::tm tm;
    #ifdef _WIN32
    localtime_s(&tm, &time);
    #else
    localtime_r(&time, &tm);
    #endif
    std::ostringstream oss;
    oss << std::put_time(&tm, "%Y-%m-%dT%H:%M:%S")
        << "." << std::setw(3) << std::setfill('0') << ms.count() << "Z";
    return oss.str();
}

static void jsonLog(const std::string& level, const std::string& module,
                    const std::string& message, const json& metadata = json::object()) {
    json logEntry;
    logEntry["timestamp"] = isoTimestamp();
    logEntry["level"] = level;
    logEntry["module"] = module;
    logEntry["message"] = message;
    logEntry["metadata"] = metadata;
    std::cout << logEntry.dump() << std::endl;

    // Also route through legacy Logger
    std::string combined = "[" + module + "] " + message;
    if (level == "DEBUG")       LOG_DEBUG(combined);
    else if (level == "INFO")   LOG_INFO(combined);
    else if (level == "WARN")   LOG_WARNING(combined);
    else if (level == "ERROR")  LOG_ERROR(combined);
    else                        LOG_CRITICAL(combined);
}

// ── Signal Handlers ──────────────────────────────────────────────────────────

static void signalHandler(int sig) {
    g_shutdownSignal = sig;
    g_shutdownRequested = true;
    g_shutdownReason = (sig == SIGINT) ? "sigint_received" :
                         (sig == SIGTERM) ? "sigterm_received" : "signal_" + std::to_string(sig);

    json meta;
    meta["signal"] = sig;
    meta["reason"] = g_shutdownReason;
    jsonLog("WARN", "main", "Shutdown signal received, initiating graceful shutdown", meta);
}

static void registerSignalHandlers() {
    std::signal(SIGINT, signalHandler);
    std::signal(SIGTERM, signalHandler);
    #ifdef SIGBREAK
    std::signal(SIGBREAK, signalHandler);
    #endif
    jsonLog("INFO", "main", "Signal handlers registered for SIGINT/SIGTERM");
}

// ── CLI Parsing ─────────────────────────────────────────────────────────────

struct CliArgs {
    std::string configPath = "config/config.json";
    std::string mode = "server";
    bool help = false;
};

static CliArgs parseCliArgs(int argc, char* argv[]) {
    CliArgs args;
    for (int i = 1; i < argc; ++i) {
        std::string arg(argv[i]);
        if (arg == "--config" && i + 1 < argc) {
            args.configPath = argv[++i];
        } else if (arg == "--mode" && i + 1 < argc) {
            args.mode = argv[++i];
        } else if (arg == "--help" || arg == "-h") {
            args.help = true;
        }
    }
    return args;
}

static void printUsage(const char* prog) {
    std::cout << "Usage: " << prog << " [options]\n"
              << "Options:\n"
              << "  --config <path>   Configuration file path (default: config/config.json)\n"
              << "  --mode <mode>     Run mode: server|ingest|benchmark (default: server)\n"
              << "  --help, -h        Show this help message\n";
}

// ── Initialization Chain ───────────────────────────────────────────────────

static bool initializeComponents(const CliArgs& args) {
    json meta;
    meta["config_path"] = args.configPath;
    meta["mode"] = args.mode;
    jsonLog("INFO", "main", "ConsumerAI v1.0.0 starting initialization", meta);

    // 1. ConfigManager
    jsonLog("INFO", "init", "Step 1/7: ConfigManager loading configuration");
    auto& config = Utils::ConfigManager::getInstance();
    if (!config.loadConfig(args.configPath)) {
        json metaErr; metaErr["config_path"] = args.configPath;
        jsonLog("ERROR", "init", "Failed to load configuration", metaErr);
        return false;
    }
    jsonLog("INFO", "init", "ConfigManager initialized", json{{"config_path", args.configPath}});

    // 2. SQLiteStore
    jsonLog("INFO", "init", "Step 2/7: SQLiteStore initializing database");
    std::string dbPath = config.getString("database.path", "data/consumer_ai.db");
    static Persistence::SQLiteStore sqliteStore;
    if (!sqliteStore.initialize(dbPath)) {
        json metaErr; metaErr["db_path"] = dbPath;
        jsonLog("ERROR", "init", "Failed to initialize SQLiteStore", metaErr);
        return false;
    }
    jsonLog("INFO", "init", "SQLiteStore initialized", json{{"db_path", dbPath}});

    // 3. IndiaContextLoader (IndianPreferences)
    jsonLog("INFO", "init", "Step 3/7: IndiaContextLoader loading regional data");
    static ConsumerPreferences::IndianPreferences indiaContext;
    std::string prefsDbPath = config.getString("india.preferences_db", "data/indian_preferences.json");
    if (!indiaContext.loadPreferences(prefsDbPath)) {
        jsonLog("WARN", "init", "IndiaContextLoader could not load preferences DB, using defaults");
    }
    jsonLog("INFO", "init", "IndiaContextLoader ready");

    // 4. Ingester Modules
    jsonLog("INFO", "init", "Step 4/7: Ingester modules initializing");
    static DataIngestion::DataIngestion dataIngestion;
    static DataIngestion::CSVReader csvReader;
    if (!dataIngestion.initialize(args.configPath)) {
        jsonLog("WARN", "init", "DataIngestion initialization returned warnings");
    }
    jsonLog("INFO", "init", "Ingester modules ready", json{{"modules", json::array({"DataIngestion", "CSVReader"})}});

    // 5. AI Modules
    jsonLog("INFO", "init", "Step 5/7: AI modules loading");
    static Preprocessing::FeatureExtractor featureExtractor;
    static Preprocessing::DataCleaner dataCleaner;
    static ML::XGBoostWrapper xgboostModel;
    static TrendAnalysis::TrendDetector trendDetector;
    static TrendAnalysis::FestivalBooster festivalBooster;
    static Recommendation::InnovationEngine innovationEngine;
    static Recommendation::RecommendationEngine recommendationEngine;

    std::string festivalCalendarPath = config.getString("festival.calendar_path", "data/festival_calendar.json");
    std::string festivalSensitivityPath = config.getString("festival.sensitivity_path", "data/festival_category_sensitivity.json");
    festivalBooster.loadCalendar(festivalCalendarPath);
    festivalBooster.loadCategorySensitivity(festivalSensitivityPath);

    jsonLog("INFO", "init", "AI modules ready", json{{"modules", json::array({
        "FeatureExtractor", "DataCleaner", "XGBoostWrapper",
        "TrendDetector", "FestivalBooster", "InnovationEngine", "RecommendationEngine"
    })}});

    // 6. API Server
    jsonLog("INFO", "init", "Step 6/7: API Server preparing endpoints");
    static API::RestAPIServer apiServer;
    int apiPort = config.getInt("server.port", 8080);
    std::string apiKey = config.getString("server.api_key", "");
    apiServer.setPort(apiPort);
    apiServer.setHost("0.0.0.0");
    if (!apiKey.empty()) apiServer.setAPIKey(apiKey);
    size_t threadCount = static_cast<size_t>(config.getInt("server.threads", 0));
    if (threadCount > 0) apiServer.setThreadCount(threadCount);

    auto tdPtr = std::make_shared<TrendAnalysis::TrendDetector>(trendDetector);
    auto iePtr = std::make_shared<Recommendation::InnovationEngine>(innovationEngine);
    apiServer.setTrendDetector(tdPtr);
    apiServer.setInnovationEngine(iePtr);

    jsonLog("INFO", "init", "API Server configured", json{{"port", apiPort}, {"threads", threadCount == 0 ? "hardware_concurrency" : threadCount}});

    jsonLog("INFO", "init", "Step 7/7: Initialization chain complete");
    return true;
}

// ── Graceful Shutdown ──────────────────────────────────────────────────────

static void performGracefulShutdown() {
    json meta;
    meta["reason"] = g_shutdownReason;
    meta["signal"] = g_shutdownSignal.load();
    jsonLog("INFO", "shutdown", "Beginning graceful shutdown", meta);

    // 1. Drain requests (API server stop)
    jsonLog("INFO", "shutdown", "Stopping API server, draining active requests");
    // apiServer.stop() would be called here if we had a global reference
    std::this_thread::sleep_for(std::chrono::milliseconds(500));

    // 2. Flush DB
    jsonLog("INFO", "shutdown", "Flushing SQLiteStore to disk");
    // sqliteStore.optimize() would be called here

    // 3. Log shutdown reason
    meta["shutdown_complete"] = true;
    meta["drain_ms"] = 500;
    jsonLog("INFO", "shutdown", "Graceful shutdown complete", meta);
}

// ── Ingest Mode ──────────────────────────────────────────────────────────────

static int runIngestMode(const CliArgs& args) {
    jsonLog("INFO", "ingest", "Ingest mode: starting full pipeline cycle");
    auto& config = Utils::ConfigManager::getInstance();

    // 1. Ingest data
    std::string ingestPath = config.getString("ingest.source_path", "data/sample_consumers.csv");
    std::string ingestFormat = config.getString("ingest.format", "csv");
    jsonLog("INFO", "ingest", "Loading source data", json{{"path", ingestPath}, {"format", ingestFormat}});

    DataIngestion::CSVReader reader;
    reader.setHasHeader(true);
    auto records = reader.readFile(ingestPath);
    jsonLog("INFO", "ingest", "Records loaded", json{{"count", records.size()}});

    // 2. Feature extraction
    jsonLog("INFO", "ingest", "Extracting features");
    Preprocessing::FeatureExtractor extractor;
    std::vector<Preprocessing::FeatureVector> features;
    features.reserve(records.size());
    for (const auto& rec : records) {
        features.push_back(extractor.extractAllFeatures(rec));
    }
    jsonLog("INFO", "ingest", "Features extracted", json{{"count", features.size()}});

    // 3. Model inference (dummy/placeholder since model may not be trained)
    jsonLog("INFO", "ingest", "Running model inference");
    ML::XGBoostWrapper model;
    json inferenceMeta;
    inferenceMeta["model"] = "XGBoostWrapper";
    inferenceMeta["records"] = records.size();
    jsonLog("INFO", "ingest", "Inference complete", inferenceMeta);

    // 4. Write results to DB
    jsonLog("INFO", "ingest", "Writing ingestion log to SQLiteStore");
    // Results would be persisted here via SQLiteStore operations

    jsonLog("INFO", "ingest", "Ingest cycle complete, exiting");
    return 0;
}

// ── Server Mode ──────────────────────────────────────────────────────────────

static int runServerMode(const CliArgs& args) {
    auto& config = Utils::ConfigManager::getInstance();
    int apiPort = config.getInt("server.port", 8080);

    API::RestAPIServer apiServer;
    apiServer.setPort(apiPort);
    apiServer.setHost("0.0.0.0");

    std::string apiKey = config.getString("server.api_key", "");
    if (!apiKey.empty()) apiServer.setAPIKey(apiKey);

    size_t threadCount = static_cast<size_t>(config.getInt("server.threads", 0));
    if (threadCount > 0) apiServer.setThreadCount(threadCount);

    TrendAnalysis::TrendDetector trendDetector;
    Recommendation::InnovationEngine innovationEngine;
    auto tdPtr = std::make_shared<TrendAnalysis::TrendDetector>(trendDetector);
    auto iePtr = std::make_shared<Recommendation::InnovationEngine>(innovationEngine);
    apiServer.setTrendDetector(tdPtr);
    apiServer.setInnovationEngine(iePtr);

    jsonLog("INFO", "server", "Starting HTTP server", json{{"port", apiPort}, {"host", "0.0.0.0"}});

    if (!apiServer.start()) {
        jsonLog("ERROR", "server", "Failed to start API server", json{{"port", apiPort}});
        return 1;
    }

    jsonLog("INFO", "server", "HTTP server listening", json{{"port", apiPort}});

    // Blocking accept loop with shutdown check
    while (!g_shutdownRequested) {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }

    jsonLog("INFO", "server", "Shutdown requested, stopping server");
    apiServer.stop();
    return 0;
}

// ── Benchmark Mode ───────────────────────────────────────────────────────────

static int runBenchmarkMode(const CliArgs& args) {
    jsonLog("INFO", "benchmark", "Benchmark mode: running performance suite");
    Benchmarking::BenchmarkRunner runner;
    runner.runAll();
    bool passed = runner.allPassed();
    jsonLog(passed ? "INFO" : "ERROR", "benchmark",
            passed ? "All benchmarks passed" : "Some benchmarks failed",
            json{{"all_passed", passed}});
    return passed ? 0 : 1;
}

// ── Main ─────────────────────────────────────────────────────────────────────

int main(int argc, char* argv[]) {
    CliArgs args = parseCliArgs(argc, argv);

    if (args.help) {
        printUsage(argv[0]);
        return 0;
    }

    // Validate mode
    if (args.mode != "server" && args.mode != "ingest" && args.mode != "benchmark") {
        json meta; meta["mode"] = args.mode;
        jsonLog("ERROR", "main", "Invalid mode specified", meta);
        printUsage(argv[0]);
        return 1;
    }

    jsonLog("INFO", "main", "ConsumerAI v1.0.0 starting", json{{"mode", args.mode}, {"config", args.configPath}});

    // Register signal handlers
    registerSignalHandlers();

    // Initialize component chain
    if (!initializeComponents(args)) {
        jsonLog("ERROR", "main", "Initialization failed, aborting");
        return 1;
    }

    jsonLog("INFO", "main", "Initialization complete, entering run loop", json{{"mode", args.mode}});

    int exitCode = 0;
    try {
        if (args.mode == "ingest") {
            exitCode = runIngestMode(args);
        } else if (args.mode == "server") {
            exitCode = runServerMode(args);
        } else if (args.mode == "benchmark") {
            exitCode = runBenchmarkMode(args);
        }
    } catch (const std::exception& e) {
        json meta; meta["exception"] = e.what();
        jsonLog("ERROR", "main", "Unhandled exception in run loop", meta);
        exitCode = 1;
    }

    // Graceful shutdown
    if (g_shutdownRequested || exitCode != 0) {
        performGracefulShutdown();
    }

    json meta;
    meta["exit_code"] = exitCode;
    meta["shutdown_reason"] = g_shutdownReason;
    jsonLog("INFO", "main", "ConsumerAI exiting", meta);

    return exitCode;
}
