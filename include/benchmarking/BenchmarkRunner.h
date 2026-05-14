#pragma once

#include <string>
#include <vector>
#include <map>
#include <chrono>
#include <nlohmann/json.hpp>

namespace ConsumerAI {
namespace Benchmarking {

using json = nlohmann::json;
using Clock = std::chrono::high_resolution_clock;
using Duration = std::chrono::duration<double, std::milli>;

struct BenchmarkResult {
    std::string name;
    std::string description;
    double duration_ms;          // Total wall-clock time
    double throughput_rows_per_sec; // For throughput benchmarks
    int64_t items_processed;
    
    // Latency percentiles (for latency benchmarks)
    double latency_p50_ms;
    double latency_p95_ms;
    double latency_p99_ms;
    
    // Pass criteria
    double target_throughput_rows_per_sec;
    double target_latency_p99_ms;
    double target_latency_p95_ms;
    
    bool passed;
    std::string failure_reason;
    
    BenchmarkResult()
        : duration_ms(0.0), throughput_rows_per_sec(0.0), items_processed(0),
          latency_p50_ms(0.0), latency_p95_ms(0.0), latency_p99_ms(0.0),
          target_throughput_rows_per_sec(0.0), target_latency_p99_ms(0.0),
          target_latency_p95_ms(0.0), passed(true) {}
    
    json toJSON() const;
};

class BenchmarkRunner {
public:
    BenchmarkRunner();
    ~BenchmarkRunner();
    
    // Run all benchmarks
    void runAll();
    
    // Individual benchmarks
    BenchmarkResult runCSVIngesterBenchmark();
    BenchmarkResult runFeatureExtractorBenchmark();
    BenchmarkResult runXGBoostPredictBenchmark();
    BenchmarkResult runAPIEndpointBenchmark();
    BenchmarkResult runSQLiteBatchInsertBenchmark();
    
    // Results
    const std::vector<BenchmarkResult>& getResults() const { return results_; }
    
    // Output
    void writeResultsJSON(const std::string& path) const;
    void printSummary() const;
    bool allPassed() const;

private:
    std::vector<BenchmarkResult> results_;
    std::string outputDir_;
    
    // Timing helpers
    struct Timer {
        Clock::time_point start;
        Timer() : start(Clock::now()) {}
        double elapsed_ms() const {
            return std::chrono::duration<double, std::milli>(Clock::now() - start).count();
        }
    };
    
    // Percentile calculation
    static double percentile(const std::vector<double>& sorted_values, double p);
    
    // Synthetic data generators
    void generateLargeCSV(const std::string& path, int64_t numRows);
    std::vector<ConsumerAI::DataIngestion::ConsumerData> generateConsumerRecords(int64_t count);
    
    // Environment setup
    bool ensureOutputDir();
};

} // namespace Benchmarking
} // namespace ConsumerAI
