#pragma once

#include <Eigen/Dense>

#include <map>
#include <string>
#include <vector>

namespace fmcg {

struct SegmentMetadata {
    std::string consumer_id;
    std::string tier;
    std::string channel;
    std::string festival_period;
};

struct SegmentProfile {
    Eigen::VectorXd mean_feature_vector;
    std::string top_tier;
    std::string top_channel;
    std::string dominant_festival_period;
    std::size_t size_n = 0;
};

class KMeansSegmenter {
public:
    void fit(const Eigen::MatrixXd& X, int k, int max_iter = 300, int seed = 42);
    void fitAutoK(const Eigen::MatrixXd& X, int max_iter = 300, int seed = 42);

    std::vector<int> predict(const Eigen::MatrixXd& X) const;
    float silhouetteScore() const;
    SegmentProfile segmentProfile(int cluster_id) const;

    int selectKByElbow(const Eigen::MatrixXd& X,
                       int min_k = 2,
                       int max_k = 10,
                       int max_iter = 300,
                       int seed = 42) const;

    void setMetadata(std::vector<SegmentMetadata> metadata);
    void setSegmentLabels(std::map<int, std::string> labels);
    void loadSegmentLabelsFromConfig(const std::string& key = "segmentation.segment_labels");

    void exportAssignmentsCsv(const std::string& path) const;

    const Eigen::MatrixXd& centroids() const { return centroids_; }
    const std::vector<int>& labels() const { return labels_; }
    double inertia() const { return inertia_; }
    int k() const { return static_cast<int>(centroids_.rows()); }

private:
    Eigen::MatrixXd centroids_;
    Eigen::MatrixXd training_data_;
    std::vector<int> labels_;
    std::vector<SegmentMetadata> metadata_;
    std::map<int, std::string> segment_labels_;
    double inertia_ = 0.0;

    static Eigen::MatrixXd initializeKMeansPlusPlus(const Eigen::MatrixXd& X,
                                                    int k,
                                                    int seed);
    static std::vector<int> assignLabels(const Eigen::MatrixXd& X,
                                         const Eigen::MatrixXd& centroids);
    static double computeInertia(const Eigen::MatrixXd& X,
                                 const Eigen::MatrixXd& centroids,
                                 const std::vector<int>& labels);
    static std::string modeString(const std::vector<std::string>& values);

    std::string segmentName(int cluster_id) const;
    void ensureFitted(const char* operation) const;
};

} // namespace fmcg
