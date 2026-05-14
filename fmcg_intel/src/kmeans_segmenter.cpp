#include "fmcg_intel/kmeans_segmenter.h"

#include "fmcg_intel/config_manager.h"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <limits>
#include <random>
#include <sstream>
#include <stdexcept>
#include <unordered_map>
#include <utility>

namespace fmcg {
namespace {

std::string csv_escape(const std::string& value) {
    if (value.find_first_of(",\"\n\r") == std::string::npos) {
        return value;
    }

    std::string escaped = "\"";
    for (char ch : value) {
        if (ch == '"') escaped += '"';
        escaped += ch;
    }
    escaped += '"';
    return escaped;
}

} // namespace

void KMeansSegmenter::fit(const Eigen::MatrixXd& X, int k, int max_iter, int seed) {
    if (X.rows() == 0 || X.cols() == 0) {
        throw std::invalid_argument("KMeansSegmenter: X must not be empty");
    }
    if (k <= 0 || k > X.rows()) {
        throw std::invalid_argument("KMeansSegmenter: k must be in [1, X.rows()]");
    }
    if (max_iter <= 0) {
        throw std::invalid_argument("KMeansSegmenter: max_iter must be positive");
    }
    if (!metadata_.empty() && metadata_.size() != static_cast<std::size_t>(X.rows())) {
        throw std::invalid_argument("KMeansSegmenter: metadata size must match X row count");
    }

    Eigen::MatrixXd centroids = initializeKMeansPlusPlus(X, k, seed);
    std::vector<int> labels(static_cast<std::size_t>(X.rows()), -1);

    for (int iter = 0; iter < max_iter; ++iter) {
        auto next_labels = assignLabels(X, centroids);
        if (next_labels == labels && iter > 0) {
            break;
        }
        labels = std::move(next_labels);

        Eigen::MatrixXd next_centroids = Eigen::MatrixXd::Zero(k, X.cols());
        std::vector<int> counts(static_cast<std::size_t>(k), 0);

        for (Eigen::Index row = 0; row < X.rows(); ++row) {
            const int cluster = labels[static_cast<std::size_t>(row)];
            next_centroids.row(cluster) += X.row(row);
            ++counts[static_cast<std::size_t>(cluster)];
        }

        for (int cluster = 0; cluster < k; ++cluster) {
            if (counts[static_cast<std::size_t>(cluster)] > 0) {
                next_centroids.row(cluster) /= counts[static_cast<std::size_t>(cluster)];
            } else {
                next_centroids.row(cluster) = centroids.row(cluster);
            }
        }

        const double shift = (centroids - next_centroids).norm();
        centroids = std::move(next_centroids);
        if (shift < 1e-6) {
            break;
        }
    }

    labels_ = assignLabels(X, centroids);
    centroids_ = std::move(centroids);
    training_data_ = X;
    inertia_ = computeInertia(training_data_, centroids_, labels_);
}

void KMeansSegmenter::fitAutoK(const Eigen::MatrixXd& X, int max_iter, int seed) {
    fit(X, selectKByElbow(X, 2, 10, max_iter, seed), max_iter, seed);
}

std::vector<int> KMeansSegmenter::predict(const Eigen::MatrixXd& X) const {
    ensureFitted("predict");
    if (X.cols() != centroids_.cols()) {
        throw std::invalid_argument("KMeansSegmenter: X column count must match fitted data");
    }
    return assignLabels(X, centroids_);
}

float KMeansSegmenter::silhouetteScore() const {
    ensureFitted("compute silhouette score");
    const Eigen::Index n = training_data_.rows();
    const int cluster_count = k();
    if (n < 2 || cluster_count < 2) {
        return 0.0f;
    }

    std::vector<std::vector<Eigen::Index>> members(static_cast<std::size_t>(cluster_count));
    for (Eigen::Index i = 0; i < n; ++i) {
        members[static_cast<std::size_t>(labels_[static_cast<std::size_t>(i)])].push_back(i);
    }

    double total = 0.0;
    for (Eigen::Index i = 0; i < n; ++i) {
        const int own_cluster = labels_[static_cast<std::size_t>(i)];
        const auto& own_members = members[static_cast<std::size_t>(own_cluster)];

        double a = 0.0;
        if (own_members.size() > 1) {
            for (Eigen::Index member : own_members) {
                if (member != i) {
                    a += (training_data_.row(i) - training_data_.row(member)).norm();
                }
            }
            a /= static_cast<double>(own_members.size() - 1);
        }

        double b = std::numeric_limits<double>::infinity();
        for (int cluster = 0; cluster < cluster_count; ++cluster) {
            if (cluster == own_cluster || members[static_cast<std::size_t>(cluster)].empty()) {
                continue;
            }

            double distance_sum = 0.0;
            for (Eigen::Index member : members[static_cast<std::size_t>(cluster)]) {
                distance_sum += (training_data_.row(i) - training_data_.row(member)).norm();
            }
            b = std::min(b, distance_sum / members[static_cast<std::size_t>(cluster)].size());
        }

        const double denom = std::max(a, b);
        total += std::isfinite(denom) && denom > 0.0 ? (b - a) / denom : 0.0;
    }

    return static_cast<float>(total / static_cast<double>(n));
}

SegmentProfile KMeansSegmenter::segmentProfile(int cluster_id) const {
    ensureFitted("build segment profile");
    if (cluster_id < 0 || cluster_id >= k()) {
        throw std::invalid_argument("KMeansSegmenter: cluster_id out of range");
    }

    SegmentProfile profile;
    profile.mean_feature_vector = Eigen::VectorXd::Zero(training_data_.cols());

    std::vector<std::string> tiers;
    std::vector<std::string> channels;
    std::vector<std::string> festival_periods;

    for (Eigen::Index row = 0; row < training_data_.rows(); ++row) {
        if (labels_[static_cast<std::size_t>(row)] != cluster_id) {
            continue;
        }

        profile.mean_feature_vector += training_data_.row(row).transpose();
        ++profile.size_n;

        if (static_cast<std::size_t>(row) < metadata_.size()) {
            const auto& meta = metadata_[static_cast<std::size_t>(row)];
            if (!meta.tier.empty()) tiers.push_back(meta.tier);
            if (!meta.channel.empty()) channels.push_back(meta.channel);
            if (!meta.festival_period.empty()) festival_periods.push_back(meta.festival_period);
        }
    }

    if (profile.size_n > 0) {
        profile.mean_feature_vector /= static_cast<double>(profile.size_n);
    }

    profile.top_tier = modeString(tiers);
    profile.top_channel = modeString(channels);
    profile.dominant_festival_period = modeString(festival_periods);
    return profile;
}

int KMeansSegmenter::selectKByElbow(const Eigen::MatrixXd& X,
                                    int min_k,
                                    int max_k,
                                    int max_iter,
                                    int seed) const {
    if (X.rows() == 0 || X.cols() == 0) {
        throw std::invalid_argument("KMeansSegmenter: X must not be empty");
    }

    min_k = std::max(1, min_k);
    max_k = std::min<int>(max_k, static_cast<int>(X.rows()));
    if (min_k > max_k) {
        throw std::invalid_argument("KMeansSegmenter: invalid k search range");
    }
    if (min_k == max_k) {
        return min_k;
    }

    std::vector<int> ks;
    std::vector<double> inertias;
    for (int candidate_k = min_k; candidate_k <= max_k; ++candidate_k) {
        KMeansSegmenter candidate;
        candidate.fit(X, candidate_k, max_iter, seed + candidate_k);
        ks.push_back(candidate_k);
        inertias.push_back(candidate.inertia());
    }

    const double x1 = static_cast<double>(ks.front());
    const double y1 = inertias.front();
    const double x2 = static_cast<double>(ks.back());
    const double y2 = inertias.back();
    const double line_norm = std::hypot(y2 - y1, x2 - x1);
    if (line_norm == 0.0) {
        return ks.front();
    }

    int best_k = ks.front();
    double best_distance = -1.0;
    for (std::size_t i = 0; i < ks.size(); ++i) {
        const double x0 = static_cast<double>(ks[i]);
        const double y0 = inertias[i];
        const double distance = std::abs((y2 - y1) * x0 - (x2 - x1) * y0 + x2 * y1 - y2 * x1) / line_norm;
        if (distance > best_distance) {
            best_distance = distance;
            best_k = ks[i];
        }
    }

    return best_k;
}

void KMeansSegmenter::setMetadata(std::vector<SegmentMetadata> metadata) {
    if (training_data_.rows() != 0 && metadata.size() != static_cast<std::size_t>(training_data_.rows())) {
        throw std::invalid_argument("KMeansSegmenter: metadata size must match fitted row count");
    }
    metadata_ = std::move(metadata);
}

void KMeansSegmenter::setSegmentLabels(std::map<int, std::string> labels) {
    segment_labels_ = std::move(labels);
}

void KMeansSegmenter::loadSegmentLabelsFromConfig(const std::string& key) {
    if (!ConfigManager::instance().has(key)) {
        return;
    }

    auto node = ConfigManager::instance().get(key);
    if (!node.is_object()) {
        throw std::invalid_argument("KMeansSegmenter: segment label config must be an object");
    }

    std::map<int, std::string> labels;
    for (auto it = node.begin(); it != node.end(); ++it) {
        labels[std::stoi(it.key())] = it.value().get<std::string>();
    }
    segment_labels_ = std::move(labels);
}

void KMeansSegmenter::exportAssignmentsCsv(const std::string& path) const {
    ensureFitted("export assignments CSV");

    std::ofstream out(path, std::ios::trunc);
    if (!out.is_open()) {
        throw std::runtime_error("KMeansSegmenter: cannot open CSV output path: " + path);
    }

    out << "consumer_id,cluster_id,segment_name\n";
    for (std::size_t i = 0; i < labels_.size(); ++i) {
        const std::string consumer_id = i < metadata_.size() && !metadata_[i].consumer_id.empty()
            ? metadata_[i].consumer_id
            : "consumer_" + std::to_string(i);
        const int cluster_id = labels_[i];
        out << csv_escape(consumer_id) << ','
            << cluster_id << ','
            << csv_escape(segmentName(cluster_id)) << '\n';
    }
}

Eigen::MatrixXd KMeansSegmenter::initializeKMeansPlusPlus(const Eigen::MatrixXd& X,
                                                          int k,
                                                          int seed) {
    std::mt19937 rng(seed);
    std::uniform_int_distribution<int> first_dist(0, static_cast<int>(X.rows()) - 1);

    Eigen::MatrixXd centroids(k, X.cols());
    centroids.row(0) = X.row(first_dist(rng));

    std::vector<double> min_distances(static_cast<std::size_t>(X.rows()), std::numeric_limits<double>::max());
    for (int centroid_idx = 1; centroid_idx < k; ++centroid_idx) {
        double total_distance = 0.0;
        for (Eigen::Index row = 0; row < X.rows(); ++row) {
            const double dist = (X.row(row) - centroids.row(centroid_idx - 1)).squaredNorm();
            auto& min_dist = min_distances[static_cast<std::size_t>(row)];
            min_dist = std::min(min_dist, dist);
            total_distance += min_dist;
        }

        if (total_distance == 0.0) {
            centroids.row(centroid_idx) = X.row(first_dist(rng));
            continue;
        }

        std::uniform_real_distribution<double> pick_dist(0.0, total_distance);
        double threshold = pick_dist(rng);
        Eigen::Index selected = X.rows() - 1;
        for (Eigen::Index row = 0; row < X.rows(); ++row) {
            threshold -= min_distances[static_cast<std::size_t>(row)];
            if (threshold <= 0.0) {
                selected = row;
                break;
            }
        }
        centroids.row(centroid_idx) = X.row(selected);
    }

    return centroids;
}

std::vector<int> KMeansSegmenter::assignLabels(const Eigen::MatrixXd& X,
                                               const Eigen::MatrixXd& centroids) {
    std::vector<int> labels(static_cast<std::size_t>(X.rows()), 0);
    for (Eigen::Index row = 0; row < X.rows(); ++row) {
        int best_cluster = 0;
        double best_distance = std::numeric_limits<double>::max();

        for (Eigen::Index cluster = 0; cluster < centroids.rows(); ++cluster) {
            const double dist = (X.row(row) - centroids.row(cluster)).squaredNorm();
            if (dist < best_distance) {
                best_distance = dist;
                best_cluster = static_cast<int>(cluster);
            }
        }

        labels[static_cast<std::size_t>(row)] = best_cluster;
    }
    return labels;
}

double KMeansSegmenter::computeInertia(const Eigen::MatrixXd& X,
                                       const Eigen::MatrixXd& centroids,
                                       const std::vector<int>& labels) {
    double inertia = 0.0;
    for (Eigen::Index row = 0; row < X.rows(); ++row) {
        inertia += (X.row(row) - centroids.row(labels[static_cast<std::size_t>(row)])).squaredNorm();
    }
    return inertia;
}

std::string KMeansSegmenter::modeString(const std::vector<std::string>& values) {
    if (values.empty()) {
        return "unknown";
    }

    std::unordered_map<std::string, int> counts;
    for (const auto& value : values) {
        ++counts[value];
    }

    return std::max_element(counts.begin(), counts.end(), [](const auto& a, const auto& b) {
        if (a.second != b.second) return a.second < b.second;
        return a.first > b.first;
    })->first;
}

std::string KMeansSegmenter::segmentName(int cluster_id) const {
    const auto it = segment_labels_.find(cluster_id);
    if (it != segment_labels_.end()) {
        return it->second;
    }
    return "Segment " + std::to_string(cluster_id);
}

void KMeansSegmenter::ensureFitted(const char* operation) const {
    if (centroids_.rows() == 0 || labels_.empty()) {
        std::ostringstream oss;
        oss << "KMeansSegmenter: cannot " << operation << " before fit";
        throw std::runtime_error(oss.str());
    }
}

} // namespace fmcg
