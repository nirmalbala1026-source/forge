#include <iostream>
#include <cstdlib>
#include "benchmarking/BenchmarkRunner.h"

using namespace ConsumerAI::Benchmarking;

int main(int argc, char* argv[]) {
    std::cout << "╔══════════════════════════════════════════════════════════════════════╗\n";
    std::cout << "║           ConsumerAI Benchmark Harness                               ║\n";
    std::cout << "║           (std::chrono high-resolution timing)                       ║\n";
    std::cout << "╠══════════════════════════════════════════════════════════════════════╣\n";
    std::cout << "║  Tests:                                                              ║\n";
    std::cout << "║    1. CSVIngester throughput      (10M rows)                         ║\n";
    std::cout << "║    2. FeatureExtractor matrix     (1M records x 32 features)         ║\n";
    std::cout << "║    3. XGBoost predict latency     (10K single-row, p50/p95/p99)      ║\n";
    std::cout << "║    4. API /predict/purchase       (100 concurrent, libcurl multi)    ║\n";
    std::cout << "║    5. SQLiteStore batchInsert     (50K records, rows/sec)            ║\n";
    std::cout << "╚══════════════════════════════════════════════════════════════════════╝\n\n";
    
    BenchmarkRunner runner;
    runner.runAll();
    
    return runner.allPassed() ? 0 : 1;
}
