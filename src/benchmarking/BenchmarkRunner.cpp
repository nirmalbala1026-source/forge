#include "benchmarking/BenchmarkRunner.h"
#include "utils/Logger.h"
#include "data_ingestion/CSVReader.h"
#include "preprocessing/FeatureExtractor.h"
#include "ml_models/XGBoostWrapper.h"
#include "persistence/SQLiteStore.h"
#include "api/RestAPIServer.h"

#include <fstream>
#include <sstream>
#include <iomanip>
#include <filesystem>
#include <random>
#include <algorithm>
#include <numeric>
#include <thread>
#include <curl/curl.h>

namespace ConsumerAI {
namespace Benchmarking {

using namespace DataIngestion;
using namespace Preprocessing;
using namespace ML;
using namespace Persistence;
using namespace API;

// ── BenchmarkResult ──────────────────────────────────────────────────────────

json BenchmarkResult::toJSON() const {
    json j;
    j["name"] = name;
    j["description"] = description;
    j["duration_ms"] = std::round(duration_ms * 100.0) / 100.0;
    j["items_processed"] = items_processed;
    j["throughput_rows_per_sec"] = std::round(throughput_rows_per_sec * 100.0) / 100.0;
    j["latency_p50_ms"] = std::round(latency_p50_ms * 100.0) / 100.0;
    j["latency_p95_ms"] = std::round(latency_p95_ms * 100.0) / 100.0;
    j["latency_p99_ms"] = std::round(latency_p99_ms * 100.0) / 100.0;
    j["target_throughput_rows_per_sec"] = target_throughput_rows_per_sec;
    j["target_latency_p99_ms"] = target_latency_p99_ms;
    j["target_latency_p95_ms"] = target_latency_p95_ms;
    j["passed"] = passed;
    if (!failure_reason.empty()) {
        j["failure_reason"] = failure_reason;
    }
    return j;
}

// ── BenchmarkRunner ────────────────────────────────────────────────────────

BenchmarkRunner::BenchmarkRunner() : outputDir_("benchmarks") {}

BenchmarkRunner::~BenchmarkRunner() {
    LOG_INFO("BenchmarkRunner destroyed");
}

void BenchmarkRunner::runAll() {
    LOG_INFO("Starting all benchmarks...");
    
    ensureOutputDir();
    
    results_.push_back(runCSVIngesterBenchmark());
    results_.push_back(runFeatureExtractorBenchmark());
    results_.push_back(runXGBoostPredictBenchmark());
    results_.push_back(runAPIEndpointBenchmark());
    results_.push_back(runSQLiteBatchInsertBenchmark());
    
    writeResultsJSON(outputDir_ + "/results.json");
    printSummary();
    
    LOG_INFO("All benchmarks completed");
}

// ── CSVIngester Benchmark (10M rows) ─────────────────────────────────────────

BenchmarkResult BenchmarkRunner::runCSVIngesterBenchmark() {
    LOG_INFO("Running CSVIngester benchmark (10M rows)...");
    BenchmarkResult result;
    result.name = "csv_ingester_throughput";
    result.description = "CSV ingestion throughput on 10M synthetic rows";
    result.target_throughput_rows_per_sec = 500000.0; // Pass: >500K rows/sec
    
    std::string csvPath = outputDir_ + "/bench_10m.csv";
    int64_t numRows = 10'000'000;
    
    // Generate 10M row CSV
    {
        Timer t;
        generateLargeCSV(csvPath, numRows);
        double genTime = t.elapsed_ms();
        LOG_INFO("CSV generation took " + std::to_string(genTime) + " ms");
    }
    
    // Benchmark ingestion
    CSVReader reader;
    reader.setHasHeader(true);
    
    Timer timer;
    auto records = reader.readFile(csvPath);
    double elapsed_ms = timer.elapsed_ms();
    
    result.items_processed = static_cast<int64_t>(records.size());
    result.duration_ms = elapsed_ms;
    result.throughput_rows_per_sec = (result.items_processed * 1000.0) / elapsed_ms;
    
    // Check pass/fail
    if (result.throughput_rows_per_sec < result.target_throughput_rows_per_sec) {
        result.passed = false;
        result.failure_reason = "Throughput " + std::to_string(static_cast<int>(result.throughput_rows_per_sec)) +
                                " rows/sec below target " + std::to_string(static_cast<int>(result.target_throughput_rows_per_sec));
    }
    
    // Cleanup
    std::filesystem::remove(csvPath);
    
    LOG_INFO("CSVIngester: " + std::to_string(result.items_processed) + " rows in " +
             std::to_string(result.duration_ms) + " ms (" +
             std::to_string(static_cast<int>(result.throughput_rows_per_sec)) + " rows/sec)");
    
    return result;
}

// ── FeatureExtractor Benchmark (1M records) ──────────────────────────────────

BenchmarkResult BenchmarkRunner::runFeatureExtractorBenchmark() {
    LOG_INFO("Running FeatureExtractor benchmark (1M records)...");
    BenchmarkResult result;
    result.name = "feature_extractor_matrix";
    result.description = "Feature matrix construction time for 1M records (32 features each)";
    
    int64_t numRecords = 1'000'000;
    auto records = generateConsumerRecords(numRecords);
    
    FeatureExtractor extractor;
    
    Timer timer;
    auto matrix = extractor.extractFeatureMatrix(records);
    double elapsed_ms = timer.elapsed_ms();
    
    result.items_processed = static_cast<int64_t>(matrix.size());
    result.duration_ms = elapsed_ms;
    result.throughput_rows_per_sec = (result.items_processed * 1000.0) / elapsed_ms;
    
    LOG_INFO("FeatureExtractor: " + std::to_string(result.items_processed) + " records in " +
             std::to_string(result.duration_ms) + " ms");
    
    return result;
}

// ── XGBoost Predict Benchmark (p50/p95/p99) ──────────────────────────────────

BenchmarkResult BenchmarkRunner::runXGBoostPredictBenchmark() {
    LOG_INFO("Running XGBoost predict latency benchmark (10K predictions)...");
    BenchmarkResult result;
    result.name = "xgboost_predict_latency";
    result.description = "XGBoost predict() latency over 10K single-row predictions";
    result.target_latency_p99_ms = 50.0;  // Pass: p99 < 50ms
    
    XGBoostWrapper model;
    
    // Train a small model for benchmarking (1000 samples, 20 features)
    const int nSamples = 1000;
    const int nFeatures = 20;
    
    Eigen::MatrixXd X_train(nSamples, nFeatures);
    Eigen::VectorXd y_train(nSamples);
    
    std::mt19937 rng(42);
    std::uniform_real_distribution<double> dist(0.0, 1.0);
    
    for (int i = 0; i < nSamples; ++i) {
        for (int j = 0; j < nFeatures; ++j) {
            X_train(i, j) = dist(rng);
        }
        y_train(i) = (dist(rng) > 0.5) ? 1.0 : 0.0;
    }
    
    XGBParams params;
    params.num_rounds = 50;  // Small model for fast training
    params.max_depth = 4;
    params.verbose_eval = 0;
    
    bool trained = model.train(X_train, y_train, params);
    if (!trained) {
        result.passed = false;
        result.failure_reason = "Model training failed";
        return result;
    }
    
    // Benchmark 10K single-row predictions
    int numPredictions = 10'000;
    std::vector<double> latencies;
    latencies.reserve(numPredictions);
    
    for (int i = 0; i < numPredictions; ++i) {
        Eigen::MatrixXd X_single(1, nFeatures);
        for (int j = 0; j < nFeatures; ++j) {
            X_single(0, j) = dist(rng);
        }
        
        Timer t;
        auto preds = model.predict(X_single);
        double latency = t.elapsed_ms();
        
        latencies.push_back(latency);
    }
    
    std::sort(latencies.begin(), latencies.end());
    
    result.items_processed = numPredictions;
    result.duration_ms = std::accumulate(latencies.begin(), latencies.end(), 0.0);
    result.latency_p50_ms = percentile(latencies, 0.50);
    result.latency_p95_ms = percentile(latencies, 0.95);
    result.latency_p99_ms = percentile(latencies, 0.99);
    
    // Check pass/fail
    if (result.latency_p99_ms > result.target_latency_p99_ms) {
        result.passed = false;
        result.failure_reason = "p99 latency " + std::to_string(result.latency_p99_ms) +
                                " ms exceeds target " + std::to_string(result.target_latency_p99_ms) + " ms";
    }
    
    LOG_INFO("XGBoost predict: p50=" + std::to_string(result.latency_p50_ms) +
             "ms, p95=" + std::to_string(result.latency_p95_ms) +
             "ms, p99=" + std::to_string(result.latency_p99_ms) + "ms");
    
    return result;
}

// ── API Endpoint Benchmark (100 concurrent requests) ─────────────────────────

static size_t curlWriteCallback(void* contents, size_t size, size_t nmemb, void* userp) {
    ((std::string*)userp)->append((char*)contents, size * nmemb);
    return size * nmemb;
}

BenchmarkResult BenchmarkRunner::runAPIEndpointBenchmark() {
    LOG_INFO("Running API endpoint /predict/purchase benchmark (100 concurrent)...");
    BenchmarkResult result;
    result.name = "api_predict_purchase_latency";
    result.description = "POST /api/v1/predict/purchase latency under 100 concurrent requests";
    result.target_latency_p95_ms = 200.0; // Pass: p95 < 200ms
    
    // Start a lightweight API server on a free port
    RestAPIServer server;
    server.setPort(18080);
    server.setAPIKey("bench-api-key");
    
    if (!server.start()) {
        result.passed = false;
        result.failure_reason = "Failed to start API server";
        return result;
    }
    
    // Give server time to start
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    
    int numRequests = 100;
    std::string url = "http://127.0.0.1:18080/api/v1/predict/purchase";
    std::string payload = R"({"consumer_features":[0.5,0.3,0.8,0.2,0.9]})";
    std::string apiKey = "bench-api-key";
    
    std::vector<double> latencies;
    latencies.reserve(numRequests);
    
    // Use libcurl multi-handle for concurrent requests
    CURLM* multi_handle = curl_multi_init();
    if (!multi_handle) {
        server.stop();
        result.passed = false;
        result.failure_reason = "Failed to initialize curl multi handle";
        return result;
    }
    
    struct curl_slist* headers = nullptr;
    headers = curl_slist_append(headers, "Content-Type: application/json");
    headers = curl_slist_append(headers, ("X-API-Key: " + apiKey).c_str());
    
    std::vector<std::string> responses(numRequests);
    std::vector<CURL*> handles(numRequests);
    
    // Record overall start time
    auto overallStart = Clock::now();
    
    for (int i = 0; i < numRequests; ++i) {
        handles[i] = curl_easy_init();
        if (!handles[i]) continue;
        
        curl_easy_setopt(handles[i], CURLOPT_URL, url.c_str());
        curl_easy_setopt(handles[i], CURLOPT_POSTFIELDS, payload.c_str());
        curl_easy_setopt(handles[i], CURLOPT_HTTPHEADER, headers);
        curl_easy_setopt(handles[i], CURLOPT_WRITEFUNCTION, curlWriteCallback);
        curl_easy_setopt(handles[i], CURLOPT_WRITEDATA, &responses[i]);
        curl_easy_setopt(handles[i], CURLOPT_TIMEOUT_MS, 5000L);
        curl_easy_setopt(handles[i], CURLOPT_NOSIGNAL, 1L);
        
        curl_multi_add_handle(multi_handle, handles[i]);
    }
    
    // Perform all requests concurrently
    int still_running = 0;
    curl_multi_perform(multi_handle, &still_running);
    
    while (still_running) {
        CURLMcode mc = curl_multi_perform(multi_handle, &still_running);
        if (mc != CURLM_OK) break;
        
        if (still_running) {
            curl_multi_wait(multi_handle, nullptr, 0, 1000, nullptr);
        }
    }
    
    double overall_ms = std::chrono::duration<double, std::milli>(Clock::now() - overallStart).count();
    
    // Collect per-request latencies (using overall time as proxy for concurrent measurement)
    // For more precise per-request timing we'd use curl's CURLINFO_TOTAL_TIME
    for (int i = 0; i < numRequests; ++i) {
        if (handles[i]) {
            double totalTime = 0.0;
            curl_easy_getinfo(handles[i], CURLINFO_TOTAL_TIME, &totalTime);
            latencies.push_back(totalTime * 1000.0); // Convert to ms
            
            curl_multi_remove_handle(multi_handle, handles[i]);
            curl_easy_cleanup(handles[i]);
        }
    }
    
    curl_slist_free_all(headers);
    curl_multi_cleanup(multi_handle);
    server.stop();
    
    std::sort(latencies.begin(), latencies.end());
    
    result.items_processed = static_cast<int64_t>(latencies.size());
    result.duration_ms = overall_ms;
    result.latency_p50_ms = percentile(latencies, 0.50);
    result.latency_p95_ms = percentile(latencies, 0.95);
    result.latency_p99_ms = percentile(latencies, 0.99);
    
    // Check pass/fail
    if (result.latency_p95_ms > result.target_latency_p95_ms) {
        result.passed = false;
        result.failure_reason = "p95 latency " + std::to_string(result.latency_p95_ms) +
                                " ms exceeds target " + std::to_string(result.target_latency_p95_ms) + " ms";
    }
    
    LOG_INFO("API /predict/purchase: p50=" + std::to_string(result.latency_p50_ms) +
             "ms, p95=" + std::to_string(result.latency_p95_ms) +
             "ms, p99=" + std::to_string(result.latency_p99_ms) + "ms");
    
    return result;
}

// ── SQLiteStore batchInsert Benchmark (50K records) ───────────────────────────

BenchmarkResult BenchmarkRunner::runSQLiteBatchInsertBenchmark() {
    LOG_INFO("Running SQLiteStore batchInsert benchmark (50K records)...");
    BenchmarkResult result;
    result.name = "sqlite_batch_insert_throughput";
    result.description = "SQLite batch insert throughput for 50K records";
    result.target_throughput_rows_per_sec = 10000.0; // Reasonable target for SQLite
    
    std::string dbPath = outputDir_ + "/bench_sqlite.db";
    
    // Clean up any previous benchmark DB
    std::filesystem::remove(dbPath);
    
    SQLiteStore store;
    if (!store.initialize(dbPath)) {
        result.passed = false;
        result.failure_reason = "Failed to initialize SQLiteStore";
        return result;
    }
    
    int numRecords = 50'000;
    
    Timer timer;
    
    // Use direct SQL execution for batch insert (benchmarking raw throughput)
    auto* conn = store.getConnectionPool().acquireConnection();
    if (conn && conn->db) {
        store.beginTransaction(conn);
        
        // Prepare insert statement
        const char* sql = "INSERT INTO sales_records (sku_id, product_name, category, region_code, state, city, sale_date, quantity, unit_price, total_amount) VALUES (?,?,?,?,?,?,?,?,?,?);";
        sqlite3_stmt* stmt = nullptr;
        sqlite3_prepare_v2(conn->db, sql, -1, &stmt, nullptr);
        
        if (stmt) {
            for (int i = 0; i < numRecords; ++i) {
                sqlite3_bind_text(stmt, 1, ("SKU_" + std::to_string(i)).c_str(), -1, SQLITE_TRANSIENT);
                sqlite3_bind_text(stmt, 2, ("Product " + std::to_string(i)).c_str(), -1, SQLITE_TRANSIENT);
                sqlite3_bind_text(stmt, 3, (i % 5 == 0) ? "food" : "personal_care", -1, SQLITE_STATIC);
                sqlite3_bind_text(stmt, 4, (i % 3 == 0) ? "NORTH" : "SOUTH", -1, SQLITE_STATIC);
                sqlite3_bind_text(stmt, 5, "Maharashtra", -1, SQLITE_STATIC);
                sqlite3_bind_text(stmt, 6, "Mumbai", -1, SQLITE_STATIC);
                sqlite3_bind_text(stmt, 7, "2024-01-15", -1, SQLITE_STATIC);
                sqlite3_bind_int(stmt, 8, 1 + (i % 10));
                sqlite3_bind_double(stmt, 9, 50.0 + (i % 100));
                sqlite3_bind_double(stmt, 10, 100.0 + (i % 200));
                
                sqlite3_step(stmt);
                sqlite3_reset(stmt);
            }
            sqlite3_finalize(stmt);
        }
        
        store.commitTransaction(conn);
    }
    
    double elapsed_ms = timer.elapsed_ms();
    
    result.items_processed = numRecords;
    result.duration_ms = elapsed_ms;
    result.throughput_rows_per_sec = (numRecords * 1000.0) / elapsed_ms;
    
    if (result.throughput_rows_per_sec < result.target_throughput_rows_per_sec) {
        result.passed = false;
        result.failure_reason = "Throughput " + std::to_string(static_cast<int>(result.throughput_rows_per_sec)) +
                                " rows/sec below target " + std::to_string(static_cast<int>(result.target_throughput_rows_per_sec));
    }
    
    // Cleanup
    std::filesystem::remove(dbPath);
    
    LOG_INFO("SQLite batch insert: " + std::to_string(numRecords) + " rows in " +
             std::to_string(elapsed_ms) + " ms (" +
             std::to_string(static_cast<int>(result.throughput_rows_per_sec)) + " rows/sec)");
    
    return result;
}

// ── Helpers ──────────────────────────────────────────────────────────────────

double BenchmarkRunner::percentile(const std::vector<double>& sorted_values, double p) {
    if (sorted_values.empty()) return 0.0;
    
    size_t n = sorted_values.size();
    double idx = p * (n - 1);
    size_t lower = static_cast<size_t>(std::floor(idx));
    size_t upper = static_cast<size_t>(std::ceil(idx));
    
    if (lower == upper) return sorted_values[lower];
    
    double weight = idx - lower;
    return sorted_values[lower] * (1.0 - weight) + sorted_values[upper] * weight;
}

void BenchmarkRunner::generateLargeCSV(const std::string& path, int64_t numRows) {
    std::ofstream file(path);
    file << "consumerId,region,city,age,gender,income,purchaseHistory,timestamp\n";
    
    for (int64_t i = 0; i < numRows; ++i) {
        file << "CUST_" << i << ","
             << ((i % 4 == 0) ? "North" : (i % 4 == 1) ? "South" : (i % 4 == 2) ? "East" : "West") << ","
             << "City" << (i % 10) << ","
             << (18 + (i % 50)) << ","
             << ((i % 2 == 0) ? "male" : "female") << ","
             << (10000.0 + (i % 50000)) << ","
             << "\"[PROD_" << (i % 5) << "]\"" << ","
             << "2024-01-" << (1 + (i % 28)) << "\n";
    }
    
    file.close();
}

std::vector<ConsumerData> BenchmarkRunner::generateConsumerRecords(int64_t count) {
    std::vector<ConsumerData> records;
    records.reserve(static_cast<size_t>(count));
    
    for (int64_t i = 0; i < count; ++i) {
        ConsumerData data;
        data.consumerId = "CUST_" + std::to_string(i);
        data.region = (i % 4 == 0) ? "North" : (i % 4 == 1) ? "South" : (i % 4 == 2) ? "East" : "West";
        data.city = "City" + std::to_string(i % 10);
        data.age = static_cast<int>(18 + (i % 50));
        data.gender = (i % 2 == 0) ? "male" : "female";
        data.income = 10000.0 + (i % 50000);
        data.purchaseHistory = {"PROD_" + std::to_string(i % 5)};
        data.preferences["category_food"] = 0.3 + (i % 10) * 0.07;
        data.timestamp = "2024-01-15";
        records.push_back(data);
    }
    
    return records;
}

bool BenchmarkRunner::ensureOutputDir() {
    if (!std::filesystem::exists(outputDir_)) {
        std::filesystem::create_directories(outputDir_);
    }
    return std::filesystem::is_directory(outputDir_);
}

// ── Output ───────────────────────────────────────────────────────────────────

void BenchmarkRunner::writeResultsJSON(const std::string& path) const {
    json root;
    root["benchmark_run_timestamp"] = "2024-11-15T00:00:00Z"; // Placeholder
    root["total_benchmarks"] = results_.size();
    root["passed"] = allPassed() ? "true" : "false";
    
    json benchmarks = json::array();
    for (const auto& r : results_) {
        benchmarks.push_back(r.toJSON());
    }
    root["benchmarks"] = benchmarks;
    
    // Summary
    json summary;
    int passed = 0, failed = 0;
    for (const auto& r : results_) {
        if (r.passed) passed++; else failed++;
    }
    summary["passed"] = passed;
    summary["failed"] = failed;
    summary["total"] = results_.size();
    root["summary"] = summary;
    
    // Pass criteria
    json criteria;
    criteria["ingestion_throughput_target_rows_per_sec"] = 500000;
    criteria["predict_p99_latency_target_ms"] = 50;
    criteria["api_p95_latency_target_ms"] = 200;
    root["pass_criteria"] = criteria;
    
    std::ofstream file(path);
    file << root.dump(2);
    file.close();
    
    LOG_INFO("Benchmark results written to " + path);
}

void BenchmarkRunner::printSummary() const {
    std::cout << "\n╔══════════════════════════════════════════════════════════════════════╗\n";
    std::cout << "║                    BENCHMARK RESULTS SUMMARY                         ║\n";
    std::cout << "╠══════════════════════════════════════════════════════════════════════╣\n";
    
    for (const auto& r : results_) {
        std::string status = r.passed ? "PASS" : "FAIL";
        std::cout << "║ " << std::setw(36) << std::left << r.name
                  << " │ " << status;
        
        if (r.throughput_rows_per_sec > 0) {
            std::cout << " │ " << static_cast<int>(r.throughput_rows_per_sec) << " rows/sec";
        }
        if (r.latency_p99_ms > 0) {
            std::cout << " │ p99=" << r.latency_p99_ms << "ms";
        }
        std::cout << "\n";
        
        if (!r.failure_reason.empty()) {
            std::cout << "║   -> " << r.failure_reason << "\n";
        }
    }
    
    std::cout << "╠══════════════════════════════════════════════════════════════════════╣\n";
    std::cout << "║ Overall: " << (allPassed() ? "ALL PASSED" : "SOME FAILED") << "\n";
    std::cout << "╚══════════════════════════════════════════════════════════════════════╝\n";
}

bool BenchmarkRunner::allPassed() const {
    for (const auto& r : results_) {
        if (!r.passed) return false;
    }
    return true;
}

} // namespace Benchmarking
} // namespace ConsumerAI
