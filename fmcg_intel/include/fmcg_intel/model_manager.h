#pragma once

#include <string>
#include <dlib/serialize.h>

namespace fmcg {

/**
 * @brief Manages serialization / deserialization of trained models
 *        to and from the /models directory (.bin files).
 */
class ModelManager {
public:
    explicit ModelManager(const std::string& models_dir);

    /// Save an arbitrary dlib-serializable object to a .bin file.
    template <typename T>
    void save(const std::string& model_name, const T& model) const {
        dlib::serialize(models_dir_ + "/" + model_name + ".bin") << model;
    }

    /// Load an arbitrary dlib-serializable object from a .bin file.
    template <typename T>
    void load(const std::string& model_name, T& model) const {
        dlib::deserialize(models_dir_ + "/" + model_name + ".bin") >> model;
    }

    /// Check whether a model file exists on disk.
    bool exists(const std::string& model_name) const;

    /// Return the full filesystem path for a given model name.
    std::string path_for(const std::string& model_name) const;

private:
    std::string models_dir_;
};

} // namespace fmcg
