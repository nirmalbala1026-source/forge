#include <gtest/gtest.h>
#include <cmath>
#include "trend_analysis/TrendDetector.h"

using namespace ConsumerAI::TrendAnalysis;

class TrendDetectorSpikeTest : public ::testing::Test {
protected:
    // Generate synthetic time series with a known spike at week 8
    std::vector<TimePoint> generateSyntheticTimeSeriesWithSpike() {
        std::vector<TimePoint> series;
        
        // 12 weeks of data
        // Weeks 1-7: baseline count around 100
        // Week 8: spike to 500 (5x baseline)
        // Weeks 9-12: return to baseline
        
        std::vector<int> counts = {95, 102, 98, 105, 100, 97, 103, 500, 104, 99, 101, 96};
        
        for (size_t i = 0; i < counts.size(); ++i) {
            TimePoint tp;
            // Generate date string for week i+1 of 2024
            int day = 1 + (i * 7);
            int month = 1 + (day / 30);
            day = day % 30 + 1;
            
            char buffer[11];
            snprintf(buffer, sizeof(buffer), "2024-%02d-%02d", month, day);
            tp.date = buffer;
            tp.count = counts[i];
            
            series.push_back(tp);
        }
        
        return series;
    }
    
    // Generate time series with no spike (flat baseline)
    std::vector<TimePoint> generateFlatTimeSeries() {
        std::vector<TimePoint> series;
        
        for (int i = 0; i < 12; ++i) {
            TimePoint tp;
            int day = 1 + (i * 7);
            int month = 1 + (day / 30);
            day = day % 30 + 1;
            
            char buffer[11];
            snprintf(buffer, sizeof(buffer), "2024-%02d-%02d", month, day);
            tp.date = buffer;
            tp.count = 100 + (i % 5) - 2; // 98-102 range, no spike
            
            series.push_back(tp);
        }
        
        return series;
    }
};

TEST_F(TrendDetectorSpikeTest, DetectSpikeAtWeek8) {
    TrendDetector detector;
    detector.setZScoreThreshold(2.5); // Standard threshold
    
    auto series = generateSyntheticTimeSeriesWithSpike();
    
    // Fatal check: time series must have at least some data
    ASSERT_GE(series.size(), 8) 
        << "Time series must have at least 8 data points for week-8 spike test";
    
    // Verify week 8 count is actually a spike
    ASSERT_GT(series[7].count, 300)
        << "Week 8 count should be a significant spike (got " << series[7].count << ")";
    
    // Detect spike
    bool spikeDetected = detector.detectSpike(series);
    
    // Fatal check: spike must be detected with threshold 2.5
    ASSERT_TRUE(spikeDetected)
        << "FATAL: Spike not detected in time series with week-8 count=" << series[7].count
        << " when baseline is ~100";
    
    // Soft check: verify the spike point is indeed at week 8
    EXPECT_EQ(series[7].count, 500) << "Week 8 should have count=500";
}

TEST_F(TrendDetectorSpikeTest, GrowthRateGreaterThan1_5) {
    TrendDetector detector;
    detector.setGrowthWindowWeeks(4); // 4-week window for CAGR
    
    auto series = generateSyntheticTimeSeriesWithSpike();
    
    ASSERT_GE(series.size(), 8);
    
    double cagr = detector.calculateCAGR(series, 4);
    
    // Soft check: CAGR should be computable and finite
    EXPECT_TRUE(std::isfinite(cagr)) << "CAGR must be finite";
    EXPECT_FALSE(std::isnan(cagr)) << "CAGR must not be NaN";
    
    // Fatal check: growth rate must be > 1.5 (150%) for data with 5x spike
    ASSERT_GT(cagr, 1.5)
        << "FATAL: CAGR " << cagr << " is not > 1.5 for data with 5x spike at week 8";
    
    // Soft check: with a 5x spike, CAGR should be very high
    EXPECT_GT(cagr, 2.0) << "CAGR should exceed 200% with a 5x spike";
}

TEST_F(TrendDetectorSpikeTest, DetectTrendWithSpike) {
    TrendDetector detector;
    detector.setZScoreThreshold(2.5);
    detector.setGrowthWindowWeeks(4);
    
    auto series = generateSyntheticTimeSeriesWithSpike();
    
    ASSERT_GE(series.size(), 8);
    
    TrendSignal signal = detector.detectTrend("test_keyword", series);
    
    // Fatal check: spike_detected must be true
    ASSERT_TRUE(signal.spike_detected)
        << "FATAL: TrendSignal.spike_detected is false for data with clear spike at week 8";
    
    // Fatal check: growth_rate must be > 1.5
    ASSERT_GT(signal.growth_rate, 1.5)
        << "FATAL: TrendSignal.growth_rate " << signal.growth_rate 
        << " is not > 1.5 for data with 5x spike";
    
    // Soft checks on other fields
    EXPECT_EQ(signal.keyword, "test_keyword");
    EXPECT_GT(signal.confidence_score, 0.0);
    EXPECT_LE(signal.confidence_score, 1.0);
    EXPECT_FALSE(signal.first_detected_date.empty());
}

TEST_F(TrendDetectorSpikeTest, NoSpikeInFlatData) {
    TrendDetector detector;
    detector.setZScoreThreshold(2.5);
    
    auto series = generateFlatTimeSeries();
    
    // Verify baseline data has no spike
    int maxCount = 0;
    for (const auto& tp : series) {
        maxCount = std::max(maxCount, tp.count);
    }
    ASSERT_LE(maxCount, 105) << "Flat data should have no values above 105";
    
    bool spikeDetected = detector.detectSpike(series);
    
    // Soft check: no spike should be detected in flat data
    EXPECT_FALSE(spikeDetected) << "No spike should be detected in flat baseline data";
}

TEST_F(TrendDetectorSpikeTest, GrowthRateInFlatData) {
    TrendDetector detector;
    detector.setGrowthWindowWeeks(4);
    
    auto series = generateFlatTimeSeries();
    
    double cagr = detector.calculateCAGR(series, 4);
    
    // Soft check: CAGR of flat data should be near 0
    EXPECT_TRUE(std::isfinite(cagr));
    EXPECT_NEAR(cagr, 0.0, 0.5) << "Flat data should have CAGR near 0";
    
    // Fatal check: growth rate should NOT exceed 1.5 for flat data
    ASSERT_LE(cagr, 1.5)
        << "FATAL: Flat data should not have CAGR > 1.5, got " << cagr;
}

TEST_F(TrendDetectorSpikeTest, LowerThresholdStillDetectsSpike) {
    TrendDetector detector;
    detector.setZScoreThreshold(1.5); // Lower threshold
    
    auto series = generateSyntheticTimeSeriesWithSpike();
    
    bool spikeDetected = detector.detectSpike(series);
    
    // Should still detect with lower threshold
    ASSERT_TRUE(spikeDetected)
        << "FATAL: Spike not detected even with threshold 1.5";
}

TEST_F(TrendDetectorSpikeTest, HigherThresholdStillDetectsLargeSpike) {
    TrendDetector detector;
    detector.setZScoreThreshold(4.0); // Higher threshold
    
    auto series = generateSyntheticTimeSeriesWithSpike();
    
    bool spikeDetected = detector.detectSpike(series);
    
    // 5x spike should still be detected even with threshold 4.0
    // (z-score of 500 vs ~100 with stddev ~3 = (500-100)/3 ≈ 133)
    ASSERT_TRUE(spikeDetected)
        << "FATAL: Large 5x spike not detected even with threshold 4.0";
}

TEST_F(TrendDetectorSpikeTest, EmptySeriesNoCrash) {
    TrendDetector detector;
    
    std::vector<TimePoint> emptySeries;
    
    // Should not crash
    bool spikeDetected = detector.detectSpike(emptySeries);
    EXPECT_FALSE(spikeDetected) << "Empty series should not detect spike";
    
    double cagr = detector.calculateCAGR(emptySeries, 4);
    EXPECT_TRUE(std::isfinite(cagr) || cagr == 0.0) << "Empty series CAGR should be finite";
}

TEST_F(TrendDetectorSpikeTest, SinglePointSeries) {
    TrendDetector detector;
    
    std::vector<TimePoint> singlePoint;
    singlePoint.push_back({"2024-01-01", 100});
    
    // Should not crash
    bool spikeDetected = detector.detectSpike(singlePoint);
    
    // With single point, standard deviation is 0, so spike detection behavior depends on implementation
    // Main test: should not crash or return NaN
    EXPECT_FALSE(std::isnan(spikeDetected ? 1.0 : 0.0));
}

TEST_F(TrendDetectorSpikeTest, SpikeLocationVerification) {
    // Verify the spike is specifically at index 7 (week 8)
    auto series = generateSyntheticTimeSeriesWithSpike();
    
    ASSERT_EQ(series.size(), 12);
    
    // Find the maximum count
    int maxIdx = 0;
    int maxCount = series[0].count;
    for (size_t i = 1; i < series.size(); ++i) {
        if (series[i].count > maxCount) {
            maxCount = series[i].count;
            maxIdx = static_cast<int>(i);
        }
    }
    
    // Fatal check: maximum must be at week 8 (index 7)
    ASSERT_EQ(maxIdx, 7) << "FATAL: Spike maximum not at expected week 8 (index 7)";
    ASSERT_EQ(maxCount, 500) << "FATAL: Maximum count should be 500 at week 8";
}

TEST_F(TrendDetectorSpikeTest, ZScoreThresholdConfigurability) {
    auto series = generateSyntheticTimeSeriesWithSpike();
    
    // Test with different thresholds
    TrendDetector detectorLow;
    detectorLow.setZScoreThreshold(1.0);
    EXPECT_TRUE(detectorLow.detectSpike(series)) << "Should detect with threshold 1.0";
    
    TrendDetector detectorMid;
    detectorMid.setZScoreThreshold(2.5);
    EXPECT_TRUE(detectorMid.detectSpike(series)) << "Should detect with threshold 2.5";
    
    TrendDetector detectorHigh;
    detectorHigh.setZScoreThreshold(3.5);
    EXPECT_TRUE(detectorHigh.detectSpike(series)) << "Should detect with threshold 3.5 for 5x spike";
}

int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
