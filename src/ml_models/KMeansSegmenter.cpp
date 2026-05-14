#include "ml_models/KMeansSegmenter.h"
#include <cmath>
#include <algorithm>
#include <limits>

namespace ConsumerAI {
namespace MLModels {

KMeansSegmenter::KMeansSegmenter(int k, int maxIterations)
    : k_(k), maxIterations_(maxIterations) {
}

KMeansSegmenter::~KMeansSegmenter() {
}

void KMeansSegmenter::fit(const std::vector<Point2D>& points) {
    if (points.empty() || k_ <= 0) return;
    
    // Initialize centroids randomly
    centroids_.clear();
    centroids_.resize(k_);
    
    // Simple random initialization from data points
    for (int i = 0; i < k_ && i < static_cast<int>(points.size()); ++i) {
        centroids_[i] = points[i];
    }
    
    assignments_.resize(points.size(), 0);
    
    // K-means iterations
    for (int iter = 0; iter < maxIterations_; ++iter) {
        bool changed = false;
        
        // Assign points to nearest centroid
        for (size_t i = 0; i < points.size(); ++i) {
            int nearest = findNearestCentroid(points[i]);
            if (nearest != assignments_[i]) {
                assignments_[i] = nearest;
                changed = true;
            }
        }
        
        // Update centroids
        updateCentroids(points);
        
        if (!changed) break;
    }
}

int KMeansSegmenter::predict(const Point2D& point) const {
    return findNearestCentroid(point);
}

std::vector<int> KMeansSegmenter::getAssignments() const {
    return assignments_;
}

std::vector<Point2D> KMeansSegmenter::getCentroids() const {
    return centroids_;
}

bool KMeansSegmenter::isValidAssignment(int assignment) const {
    return assignment >= 0 && assignment < k_;
}

double KMeansSegmenter::calculateSilhouetteScore(const std::vector<Point2D>& points) const {
    if (points.empty() || assignments_.empty()) return 0.0;
    
    double totalScore = 0.0;
    int validPoints = 0;
    
    for (size_t i = 0; i < points.size(); ++i) {
        int clusterId = assignments_[i];
        
        double a = meanIntraClusterDistance(points, clusterId, static_cast<int>(i));
        double b = meanNearestClusterDistance(points, clusterId, static_cast<int>(i));
        
        double max_ab = std::max(a, b);
        if (max_ab > 0) {
            totalScore += (b - a) / max_ab;
            validPoints++;
        }
    }
    
    return validPoints > 0 ? totalScore / validPoints : 0.0;
}

double KMeansSegmenter::distance(const Point2D& a, const Point2D& b) const {
    double dx = a.x - b.x;
    double dy = a.y - b.y;
    return std::sqrt(dx * dx + dy * dy);
}

int KMeansSegmenter::findNearestCentroid(const Point2D& point) const {
    double minDist = std::numeric_limits<double>::max();
    int nearest = 0;
    
    for (int i = 0; i < static_cast<int>(centroids_.size()); ++i) {
        double dist = distance(point, centroids_[i]);
        if (dist < minDist) {
            minDist = dist;
            nearest = i;
        }
    }
    
    return nearest;
}

void KMeansSegmenter::updateCentroids(const std::vector<Point2D>& points) {
    std::vector<Point2D> newCentroids(k_, {0.0, 0.0});
    std::vector<int> counts(k_, 0);
    
    for (size_t i = 0; i < points.size(); ++i) {
        int cluster = assignments_[i];
        newCentroids[cluster].x += points[i].x;
        newCentroids[cluster].y += points[i].y;
        counts[cluster]++;
    }
    
    for (int i = 0; i < k_; ++i) {
        if (counts[i] > 0) {
            newCentroids[i].x /= counts[i];
            newCentroids[i].y /= counts[i];
        }
    }
    
    centroids_ = newCentroids;
}

double KMeansSegmenter::meanIntraClusterDistance(const std::vector<Point2D>& points, int clusterId, int pointIdx) const {
    double totalDist = 0.0;
    int count = 0;
    
    for (size_t i = 0; i < points.size(); ++i) {
        if (i != static_cast<size_t>(pointIdx) && assignments_[i] == clusterId) {
            totalDist += distance(points[pointIdx], points[i]);
            count++;
        }
    }
    
    return count > 0 ? totalDist / count : 0.0;
}

double KMeansSegmenter::meanNearestClusterDistance(const std::vector<Point2D>& points, int clusterId, int pointIdx) const {
    double minMeanDist = std::numeric_limits<double>::max();
    
    for (int c = 0; c < k_; ++c) {
        if (c == clusterId) continue;
        
        double totalDist = 0.0;
        int count = 0;
        
        for (size_t i = 0; i < points.size(); ++i) {
            if (assignments_[i] == c) {
                totalDist += distance(points[pointIdx], points[i]);
                count++;
            }
        }
        
        if (count > 0) {
            double meanDist = totalDist / count;
            minMeanDist = std::min(minMeanDist, meanDist);
        }
    }
    
    return minMeanDist < std::numeric_limits<double>::max() ? minMeanDist : 0.0;
}

} // namespace MLModels
} // namespace ConsumerAI
