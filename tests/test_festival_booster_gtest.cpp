#include <gtest/gtest.h>
#include "trend_analysis/FestivalBooster.h"
#include <fstream>
#include <filesystem>

using namespace ConsumerAI::TrendAnalysis;

class FestivalBoosterTest : public ::testing::Test {
protected:
    std::string calendarPath = "test_festival_calendar.json";
    std::string sensitivityPath = "test_festival_sensitivity.json";
    
    void SetUp() override {
        // Create test festival calendar
        std::string calendarJson = R"([{"name": "TestDiwali", "region": "all", "date": "2024-11-01", "impact_score": 1.0, "high_impact_categories": ["sweets", "gifts"], "medium_impact_categories": ["food", "apparel"], "low_impact_categories": ["groceries"]}])";
        
        std::ofstream calFile(calendarPath);
        calFile << calendarJson;
        calFile.close();
        
        // Create test category sensitivity
        std::string sensitivityJson = R"([{"category": "sweets", "level": "very_high", "base_multiplier": 2.5}])";
        
        std::ofstream sensFile(sensitivityPath);
        sensFile << sensitivityJson;
        sensFile.close();
    }
    
    void TearDown() override {
        if (std::filesystem::exists(calendarPath)) {
            std::filesystem::remove(calendarPath);
        }
        if (std::filesystem::exists(sensitivityPath)) {
            std::filesystem::remove(sensitivityPath);
        }
    }
};

TEST_F(FestivalBoosterTest, LoadCalendar) {
    FestivalBooster booster;
    EXPECT_TRUE(booster.loadCalendar(calendarPath));
    EXPECT_TRUE(booster.hasCalendarLoaded());
    EXPECT_EQ(booster.getFestivalCount(), 1);
}

TEST_F(FestivalBoosterTest, LoadCategorySensitivity) {
    FestivalBooster booster;
    EXPECT_TRUE(booster.loadCategorySensitivity(sensitivityPath));
    EXPECT_TRUE(booster.hasSensitivityLoaded());
    EXPECT_EQ(booster.getCategoryCount(), 1);
}

TEST_F(FestivalBoosterTest, GetFestivalMultiplierOnFestivalDate) {
    FestivalBooster booster;
    booster.loadCalendar(calendarPath);
    booster.loadCategorySensitivity(sensitivityPath);
    
    double multiplier = booster.getFestivalMultiplier("all", "2024-11-01", "sweets");
    EXPECT_GT(multiplier, 1.0);
    EXPECT_DOUBLE_EQ(multiplier, 3.5);
}

TEST_F(FestivalBoosterTest, ApplyToForecast) {
    FestivalBooster booster;
    booster.loadCalendar(calendarPath);
    booster.loadCategorySensitivity(sensitivityPath);
    
    std::vector<double> forecast = {100.0, 100.0, 100.0};
    std::vector<double> adjusted = booster.applyToForecast(forecast, "all", "sweets", "2024-11-01");
    
    EXPECT_EQ(adjusted.size(), 3);
    EXPECT_DOUBLE_EQ(adjusted[0], 350.0);
}

TEST_F(FestivalBoosterTest, DaysBetweenCalculation) {
    FestivalBooster booster;
    int days = booster.daysBetween("2024-01-01", "2024-01-10");
    EXPECT_EQ(days, 9);
}

TEST_F(FestivalBoosterTest, IsFestivalPeriod) {
    FestivalBooster booster;
    booster.loadCalendar(calendarPath);
    
    EXPECT_TRUE(booster.isFestivalPeriod("all", "2024-11-01"));
    EXPECT_FALSE(booster.isFestivalPeriod("all", "2024-06-01"));
}

TEST_F(FestivalBoosterTest, ProximityDecay) {
    FestivalBooster booster;
    ProximityConfig config;
    config.full_boost_days = 3;
    config.decay_start_days = 14;
    booster.setProximityConfig(config);
    
    booster.loadCalendar(calendarPath);
    booster.loadCategorySensitivity(sensitivityPath);
    
    // On festival date - full boost
    double onFestival = booster.getFestivalMultiplier("all", "2024-11-01", "sweets");
    EXPECT_DOUBLE_EQ(onFestival, 3.5);
    
    // 5 days away - partial boost (in decay range)
    double decay5 = booster.getFestivalMultiplier("all", "2024-10-27", "sweets");
    EXPECT_GT(decay5, 1.0);
    EXPECT_LT(decay5, 3.5);
}

TEST_F(FestivalBoosterTest, RegionalFestival) {
    FestivalBooster booster;
    
    // Create regional festival calendar
    std::string regionalJson = R"([{"name": "Onam", "region": "kerala", "date": "2024-09-15", "impact_score": 0.9, "high_impact_categories": ["food"]}])";
    std::ofstream calFile("test_regional.json");
    calFile << regionalJson;
    calFile.close();
    
    booster.loadCalendar("test_regional.json");
    booster.loadCategorySensitivity(sensitivityPath);
    
    // Matching region
    double kerala = booster.getFestivalMultiplier("kerala", "2024-09-15", "food");
    EXPECT_GT(kerala, 1.0);
    
    // Non-matching region
    double tamilnadu = booster.getFestivalMultiplier("tamilnadu", "2024-09-15", "food");
    EXPECT_DOUBLE_EQ(tamilnadu, 1.0);
    
    std::filesystem::remove("test_regional.json");
}

TEST_F(FestivalBoosterTest, DefaultMultiplierWhenNoData) {
    FestivalBooster booster;
    
    // Without loading calendar
    double multiplier = booster.getFestivalMultiplier("all", "2024-11-01", "sweets");
    EXPECT_DOUBLE_EQ(multiplier, 1.0);
}

TEST_F(FestivalBoosterTest, ElementWiseMultiplication) {
    FestivalBooster booster;
    booster.loadCalendar(calendarPath);
    booster.loadCategorySensitivity(sensitivityPath);
    
    std::vector<double> forecast = {50.0, 100.0, 150.0, 200.0};
    std::vector<double> adjusted = booster.applyToForecast(forecast, "all", "sweets", "2024-11-01");
    
    EXPECT_EQ(adjusted.size(), 4);
    EXPECT_DOUBLE_EQ(adjusted[0], 175.0); // 50 * 3.5
    EXPECT_DOUBLE_EQ(adjusted[1], 350.0); // 100 * 3.5
    EXPECT_DOUBLE_EQ(adjusted[2], 525.0); // 150 * 3.5
    EXPECT_DOUBLE_EQ(adjusted[3], 700.0); // 200 * 3.5
}

TEST_F(FestivalBoosterTest, GetUpcomingFestivals) {
    FestivalBooster booster;
    booster.loadCalendar(calendarPath);
    
    auto festivals = booster.getUpcomingFestivals("all", "2024-10-01", 60);
    EXPECT_GT(festivals.size(), 0);
}

int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
