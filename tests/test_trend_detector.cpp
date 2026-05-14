#include "trend_analysis/TrendDetector.h"
#include <cassert>
#include <iostream>

void test_trend_detector() {
    using namespace ConsumerAI::TrendAnalysis;
    
    std::cout << "Testing TrendDetector..." << std::endl;
    
    // Test 1: Initialize detector
    TrendDetector detector;
    detector.setZScoreThreshold(2.5);
    detector.setGrowthWindowWeeks(4);
    detector.setNationalTrendThreshold(3);
    
    std::cout << "✓ TrendDetector initialized" << std::endl;
    
    // Test 2: Spike detection
    std::vector<TimePoint> timeSeriesWithSike = {
        {"2024-01-01", 100},
        {"2024-01-08", 105},
        {"2024-01-15", 110},
        {"2024-01-22", 115},
        {"2024-01-29", 120},
        {"2024-02-05", 250}  // Spike
    };
    
    bool spikeDetected = detector.detectSpike(timeSeriesWithSike);
    assert(spikeDetected == true);
    std::cout << "✓ Spike detection works" << std::endl;
    
    // Test 3: No spike detection
    std::vector<TimePoint> timeSeriesNoSpike = {
        {"2024-01-01", 100},
        {"2024-01-08", 105},
        {"2024-01-15", 110},
        {"2024-01-22", 115},
        {"2024-01-29", 120},
        {"2024-02-05", 125}
    };
    
    spikeDetected = detector.detectSpike(timeSeriesNoSpike);
    assert(spikeDetected == false);
    std::cout << "✓ No spike correctly identified" << std::endl;
    
    // Test 4: CAGR calculation
    double cagr = detector.calculateCAGR(timeSeriesWithSike, 4);
    assert(cagr > 0.0);
    std::cout << "✓ CAGR calculation: " << cagr << std::endl;
    
    // Test 5: Single trend detection
    TrendSignal signal = detector.detectTrend("test_keyword", timeSeriesWithSike);
    assert(signal.keyword == "test_keyword");
    assert(signal.spike_detected == true);
    assert(signal.growth_rate > 0.0);
    assert(signal.confidence_score > 0.0);
    std::cout << "✓ Single trend detection works" << std::endl;
    
    // Test 6: Multi-region trend detection
    std::map<std::string, std::vector<TimePoint>> regionalData;
    regionalData["Maharashtra"] = {
        {"2024-01-01", 100},
        {"2024-01-08", 120},
        {"2024-01-15", 140},
        {"2024-01-22", 160},
        {"2024-01-29", 180},
        {"2024-02-05", 200}
    };
    regionalData["Karnataka"] = {
        {"2024-01-01", 80},
        {"2024-01-08", 100},
        {"2024-01-15", 120},
        {"2024-01-22", 140},
        {"2024-01-29", 160},
        {"2024-02-05", 180}
    };
    regionalData["Tamil Nadu"] = {
        {"2024-01-01", 90},
        {"2024-01-08", 110},
        {"2024-01-15", 130},
        {"2024-01-22", 150},
        {"2024-01-29", 170},
        {"2024-02-05", 190}
    };
    regionalData["Delhi"] = {
        {"2024-01-01", 50},
        {"2024-01-08", 55},
        {"2024-01-15", 60},
        {"2024-01-22", 65},
        {"2024-01-29", 70},
        {"2024-02-05", 75}
    };
    
    auto multiRegionSignals = detector.detectMultiRegionTrends("regional_keyword", regionalData);
    assert(!multiRegionSignals.empty());
    assert(multiRegionSignals[0].affected_states.size() == 4);
    std::cout << "✓ Multi-region trend detection works" << std::endl;
    std::cout << "  Trend type: " << multiRegionSignals[0].trend_type << std::endl;
    
    // Test 7: National emerging trend detection
    std::map<std::string, double> regionalGrowthRates;
    regionalGrowthRates["Maharashtra"] = 0.8;
    regionalGrowthRates["Karnataka"] = 0.7;
    regionalGrowthRates["Tamil Nadu"] = 0.6;
    regionalGrowthRates["Delhi"] = 0.1;
    
    bool isNational = detector.isNationalEmergingTrend(regionalGrowthRates);
    assert(isNational == true);
    std::cout << "✓ National emerging trend detection works" << std::endl;
    
    // Test 8: Not national emerging trend
    std::map<std::string, double> lowGrowthRates;
    lowGrowthRates["Maharashtra"] = 0.1;
    lowGrowthRates["Karnataka"] = 0.15;
    lowGrowthRates["Tamil Nadu"] = 0.1;
    
    isNational = detector.isNationalEmergingTrend(lowGrowthRates);
    assert(isNational == false);
    std::cout << "✓ Non-national trend correctly identified" << std::endl;
    
    // Test 9: Database initialization
    bool dbInit = detector.initializeDatabase("test_trend_signals.db");
    assert(dbInit == true);
    std::cout << "✓ Database initialization works" << std::endl;
    
    // Test 10: Persist signal
    bool persisted = detector.persistSignal(signal);
    assert(persisted == true);
    std::cout << "✓ Signal persistence works" << std::endl;
    
    // Test 11: Persist multiple signals
    bool persistedAll = detector.persistSignals(multiRegionSignals);
    assert(persistedAll == true);
    std::cout << "✓ Multiple signals persistence works" << std::endl;
    
    // Test 12: Get top trends
    auto topTrends = detector.getTopTrends(5);
    assert(!topTrends.empty());
    std::cout << "✓ Get top trends works" << std::endl;
    std::cout << "  Top trends count: " << topTrends.size() << std::endl;
    
    // Test 13: Get trends by keyword
    auto keywordTrends = detector.getTrendsByKeyword("test_keyword");
    assert(!keywordTrends.empty());
    std::cout << "✓ Get trends by keyword works" << std::endl;
    
    // Test 14: Delete signal
    bool deleted = detector.deleteSignal("test_keyword");
    assert(deleted == true);
    std::cout << "✓ Signal deletion works" << std::endl;
    
    // Test 15: Clear old signals
    detector.clearOldSignals(90);
    std::cout << "✓ Clear old signals works" << std::endl;
    
    std::cout << "\nAll TrendDetector tests passed!" << std::endl;
}
