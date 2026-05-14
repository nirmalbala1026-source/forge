#pragma once

#include <vector>
#include <string>
#include <random>

namespace ConsumerAI {
namespace MLModels {

struct Point2D {
    double x;
    double y;
};

class KMeansSegmenter {
public:
    KMeansSegmenter(int k = 3, int maxIterations = 100);
    ~KMeansSegmenter();
    
    // Fit on data points
    void fit(const std::vector<Point2D>& points);
    
    // Predict cluster for a point
    int predict(const Point2D& point) const;
    
    // Get all cluster assignments
    std::vector<int> getAssignments() const { return assignments_; }
    
    // Get cluster centroids
    std::vector<Point2D> getCentroids() const { return centroids_; }
    
    // Calculate silhouette score (simplified)
    double calculateSilhouetteScore(const std::vector<Point2D>& points) const;
    
    // Check if point is assigned to valid cluster
    bool isValidAssignment(int assignment) const;

private:
    int k_;
    int maxIterations_;
    std::vector<Point2D> centroids_;
    std::vector<int> assignments_;
    
    double distance(const Point2D& a, const Point2D& b) const;
    int findNearestCentroid(const Point2D& point) const;
    void updateCentroids(const std::vector<Point2D>& points);
    double meanIntraClusterDistance(const std::vector<Point2D>& points, int clusterId, int pointIdx) const;
    double meanNearestClusterDistance(const std::vector<Point2D>& points, int clusterId, int pointIdx) const;
};

} // namespace MLModels
} // namespace ConsumerAI
