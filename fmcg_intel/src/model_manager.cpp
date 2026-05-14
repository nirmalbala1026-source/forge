#include "fmcg_intel/model_manager.h"

#include <filesystem>

namespace fmcg {

ModelManager::ModelManager(const std::string& models_dir)
    : models_dir_(models_dir)
{
    // Create the directory if it doesn't exist
    std::filesystem::create_directories(models_dir_);
}

bool ModelManager::exists(const std::string& model_name) const {
    return std::filesystem::exists(path_for(model_name));
}

std::string ModelManager::path_for(const std::string& model_name) const {
    return models_dir_ + "/" + model_name + ".bin";
}

} // namespace fmcg
