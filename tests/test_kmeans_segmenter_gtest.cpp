#include <gtest/gtest.h>
#include <random>
#include <cmath>
#include "ml_models/KMeansSegmenter.h"

using namespace ConsumerAI::MLModels;

class KMeansSegmenterTest : public ::testing::Test {
protected:
    std::vector<Point2D> generateRandom2DPoints(size_t count, int seed = 42) {
        std::vector<Point2D> points;
        points.reserve(count);
        
        std::mt19937 gen(seed);
        
        // Generate 3 clusters for better silhouette score
        // Cluster 1: centered at (0, 0)
        std::normal_distribution<double> dist1_x(0.0, 0.5);
        std::normal_distribution<double> dist1_y(0.0, 0.5);
        
        // Cluster 2: centered at (5, 5)
        std::normal_distribution<double> dist2_x(5.0, 0.5);
        std::normal_distribution<double> dist2_y(5.0, 0.5);
        
        // Cluster 3: centered at (10, 0)
        std::normal_distribution<double> dist3_x(10.0, 0.5);
        std::normal_distribution<double> dist3_y(0.0, 0.5);
        
        for (size_t i = 0; i < count; ++i) {
            Point2D point;
            if (i % 3 == 0) {
                point.x = dist1_x(gen);
                point.y = dist1_y(gen);
            } else if (i % 3 == 1) {
                point.x = dist2_x(gen);
                point.y = dist2_y(gen);
            } else {
                point.x = dist3_x(gen);
                point.y = dist3_y(gen);
            }
            points.push_back(point);
        }
        
        return points;
    }
};

TEST_F(KMeansSegmenterTest, Fit500PointsK3) {
    // Generate 500 random 2D points with 3 natural clusters
    size_t numPoints = 500;
    auto points = generateRandom2DPoints(numPoints);
    
    // Fatal check: must have exactly 500 points
    ASSERT_EQ(points.size(), numPoints) 
        << "Failed to generate " << numPoints << " test points";
    
    KMeansSegmenter segmenter(3, 100);
    
    // Fit the model
    segmenter.fit(points);
    
    // Get assignments
    auto assignments = segmenter.getAssignments();
    
    // Fatal check: every point must have an assignment
    ASSERT_EQ(assignments.size(), numPoints)
        << "Every point must be assigned to a cluster";
    
    // Soft check: verify centroids exist
    auto centroids = segmenter.getCentroids();
    EXPECT_EQ(centroids.size(), 3) << "Should have exactly 3 centroids for k=3";
}

TEST_F(KMeansSegmenterTest, AllPointsAssignedValidCluster) {
    size_t numPoints = 500;
    auto points = generateRandom2DPoints(numPoints);
    
    ASSERT_EQ(points.size(), numPoints);
    
    KMeansSegmenter segmenter(3, 100);
    segmenter.fit(points);
    
    auto assignments = segmenter.getAssignments();
    ASSERT_EQ(assignments.size(), numPoints);
    
    // Fatal check: each point assigned to cluster 0, 1, or 2
    for (size_t i = 0; i < assignments.size(); ++i) {
        ASSERT_TRUE(segmenter.isValidAssignment(assignments[i]))
            << "FATAL: Point " << i << " assigned to invalid cluster " << assignments[i]
            << ", expected 0-2";
        
        EXPECT_GE(assignments[i], 0) << "Assignment must be >= 0";
        EXPECT_LE(assignments[i], 2) << "Assignment must be <= 2 for k=3";
    }
}

TEST_F(KMeansSegmenterTest, SilhouetteScoreGreaterThan0_3) {
    size_t numPoints = 500;
    auto points = generateRandom2DPoints(numPoints);
    
    ASSERT_EQ(points.size(), numPoints);
    
    KMeansSegmenter segmenter(3, 100);
    segmenter.fit(points);
    
    // Fatal check: assignments must exist before calculating silhouette
    auto assignments = segmenter.getAssignments();
    ASSERT_EQ(assignments.size(), numPoints)
        << "Cannot compute silhouette without assignments";
    
    double silhouette = segmenter.calculateSilhouetteScore(points);
    
    // Soft check: silhouette should be computable
    EXPECT_FALSE(std::isnan(silhouette)) << "Silhouette score should not be NaN";
    EXPECT_TRUE(std::isfinite(silhouette)) << "Silhouette score should be finite";
    
    // Fatal check: silhouette score must be > 0.3 for well-separated clusters
    ASSERT_GT(silhouette, 0.3)
        << "FATAL: Silhouette score " << silhouette 
        << " is not > 0.3 for well-separated 3-cluster data";
    
    // Soft check: should be reasonably good (> 0.5 for well-separated)
    EXPECT_GT(silhouette, 0.5)
        << "Silhouette score should ideally be > 0.5 for clearly separated clusters";
}

TEST_F(KMeansSegmenterTest, PredictAssignsToValidCluster) {
    size_t numPoints = 500;
    auto points = generateRandom2DPoints(numPoints);
    
    KMeansSegmenter segmenter(3, 100);
    segmenter.fit(points);
    
    // Test prediction on a new point near cluster center (0, 0)
    Point2D nearCluster1 = {0.1, -0.1};
    int pred1 = segmenter.predict(nearCluster1);
    EXPECT_GE(pred1, 0);
    EXPECT_LE(pred1, 2);
    
    // Test prediction on a new point near cluster center (5, 5)
    Point2D nearCluster2 = {5.2, 4.9};
    int pred2 = segmenter.predict(nearCluster2);
    EXPECT_GE(pred2, 0);
    EXPECT_LE(pred2, 2);
    
    // Test prediction on a new point near cluster center (10, 0)
    Point2D nearCluster3 = {9.8, 0.2};
    int pred3 = segmenter.predict(nearCluster3);
    EXPECT_GE(pred3, 0);
    EXPECT_LE(pred3, 2);
}

TEST_F(KMeansSegmenterTest, CentroidsAreValidPoints) {
    size_t numPoints = 500;
    auto points = generateRandom2DPoints(numPoints);
    
    KMeansSegmenter segmenter(3, 100);
    segmenter.fit(points);
    
    auto centroids = segmenter.getCentroids();
    
    ASSERT_EQ(centroids.size(), 3);
    
    for (size_t i = 0; i < centroids.size(); ++i) {
        EXPECT_TRUE(std::isfinite(centroids[i].x))
            << "Centroid " << i << " x-coordinate is not finite";
        EXPECT_TRUE(std::isfinite(centroids[i].y))
            << "Centroid " << i << " y-coordinate is not finite";
        
        ASSERT_TRUE(std::isfinite(centroids[i].x))
            << "FATAL: Centroid " << i << " x is non-finite";
        ASSERT_TRUE(std::isfinite(centroids[i].y))
            << "FATAL: Centroid " << i << " y is non-finite";
    }
}

TEST_F(KMeansSegmenterTest, EmptyInputHandling) {
    std::vector<Point2D> emptyPoints;
    
    KMeansSegmenter segmenter(3, 100);
    segmenter.fit(emptyPoints);
    
    // Should not crash
    auto assignments = segmenter.getAssignments();
    EXPECT_TRUE(assignments.empty());
    
    auto centroids = segmenter.getCentroids();
    // Centroids may still be initialized
    EXPECT_EQ(centroids.size(), 3);
}

TEST_F(KMeansSegmenterTest, SinglePointHandling) {
    std::vector<Point2D> singlePoint = {{1.0, 2.0}};
    
    KMeansSegmenter segmenter(3, 100);
    segmenter.fit(singlePoint);
    
    auto assignments = segmenter.getAssignments();
    ASSERT_EQ(assignments.size(), 1);
    EXPECT_TRUE(segmenter.isValidAssignment(assignments[0]));
}

TEST_F(KMeansSegmenterTest, DeterministicWithSameSeed) {
    // Generate identical data with same seed
    auto points1 = generateRandom2DPoints(500, 12345);
    auto points2 = generateRandom2DPoints(500, 12345);
    
    // Verify data is identical
    for (size_t i = 0; i < points1.size(); ++i) {
        EXPECT_DOUBLE_EQ(points1[i].x, points2[i].x);
        EXPECT_DOUBLE_EQ(points1[i].y, points2[i].y);
    }
    
    KMeansSegmenter segmenter1(3, 100);
    segmenter1.fit(points1);
    
    KMeansSegmenter segmenter2(3, 100);
    segmenter2.fit(points2);
    
    // With deterministic initialization (first k points), assignments should match
    auto assignments1 = segmenter1.getAssignments();
    auto assignments2 = segmenter2.getAssignments();
    
    ASSERT_EQ(assignments1.size(), assignments2.size());
    
    for (size_t i = 0; i < assignments1.size(); ++i) {
        EXPECT_EQ(assignments1[i], assignments2[i])
            << "Assignment mismatch at index " << i << " for identical data";
    }
}

TEST_F(KMeansSegmenterTest, AllClustersUsedWithWellSeparatedData) {
    size_t numPoints = 500;
    auto points = generateRandom2DPoints(numPoints);
    
    KMeansSegmenter segmenter(3, 100);
    segmenter.fit(points);
    
    auto assignments = segmenter.getAssignments();
    
    // Count cluster usage
    int cluster0Count = 0;
    int cluster1Count = 0;
    int cluster2Count = 0;
    
    for (int assignment : assignments) {
        if (assignment == 0) cluster0Count++;
        else if (assignment == 1) cluster1Count++;
        else if (assignment == 2) cluster2Count++;
    }
    
    // With 3 well-separated clusters, all 3 should be used
    EXPECT_GT(cluster0Count, 0) << "Cluster 0 should have points assigned";
    EXPECT_GT(cluster1Count, 0) << "Cluster 1 should have points assigned";
    EXPECT_GT(cluster2Count, 0) << "Cluster 2 should have points assigned";
    
    // Total should match
    EXPECT_EQ(cluster0Count + cluster1Count + cluster2Count, numPoints)
        << "All " << numPoints << " points must be assigned to one of 3 clusters";
}

int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
