#include "utils/ConfigManager.h"
#include "utils/Logger.h"
#include <algorithm>

namespace ConsumerAI {
namespace Utils {

ConfigManager& ConfigManager::getInstance() {
    static ConfigManager instance;
    return instance;
}

ConfigManager::ConfigManager() {
    LOG_INFO("ConfigManager initialized");
}

ConfigManager::~ConfigManager() {
    LOG_INFO("ConfigManager destroyed");
}

bool ConfigManager::loadConfig(const std::string& configPath) {
    LOG_INFO("Loading config from: " + configPath);
    
    std::ifstream file(configPath);
    if (!file.is_open()) {
        LOG_ERROR("Failed to open config file: " + configPath);
        return false;
    }
    
    configPath_ = configPath;
    std::string line;
    
    while (std::getline(file, line)) {
        // Skip comments and empty lines
        if (line.empty() || line[0] == '#' || line[0] == ';') {
            continue;
        }
        
        std::string key, value;
        if (parseLine(line, key, value)) {
            configValues_[key] = value;
        }
    }
    
    file.close();
    LOG_INFO("Config loaded with " + std::to_string(configValues_.size()) + " values");
    return true;
}

bool ConfigManager::saveConfig(const std::string& configPath) {
    LOG_INFO("Saving config to: " + configPath);
    
    std::ofstream file(configPath);
    if (!file.is_open()) {
        LOG_ERROR("Failed to open config file for writing: " + configPath);
        return false;
    }
    
    for (const auto& [key, value] : configValues_) {
        file << key << "=" << value << std::endl;
    }
    
    file.close();
    LOG_INFO("Config saved successfully");
    return true;
}

std::string ConfigManager::getString(const std::string& key, 
                                     const std::string& defaultValue) {
    auto it = configValues_.find(key);
    return it != configValues_.end() ? it->second : defaultValue;
}

int ConfigManager::getInt(const std::string& key, int defaultValue) {
    auto it = configValues_.find(key);
    if (it != configValues_.end()) {
        try {
            return std::stoi(it->second);
        } catch (...) {
            LOG_WARNING("Failed to parse int for key: " + key);
        }
    }
    return defaultValue;
}

double ConfigManager::getDouble(const std::string& key, double defaultValue) {
    auto it = configValues_.find(key);
    if (it != configValues_.end()) {
        try {
            return std::stod(it->second);
        } catch (...) {
            LOG_WARNING("Failed to parse double for key: " + key);
        }
    }
    return defaultValue;
}

bool ConfigManager::getBool(const std::string& key, bool defaultValue) {
    auto it = configValues_.find(key);
    if (it != configValues_.end()) {
        std::string value = it->second;
        std::transform(value.begin(), value.end(), value.begin(), ::tolower);
        return value == "true" || value == "1" || value == "yes";
    }
    return defaultValue;
}

void ConfigManager::setString(const std::string& key, const std::string& value) {
    configValues_[key] = value;
}

void ConfigManager::setInt(const std::string& key, int value) {
    configValues_[key] = std::to_string(value);
}

void ConfigManager::setDouble(const std::string& key, double value) {
    configValues_[key] = std::to_string(value);
}

void ConfigManager::setBool(const std::string& key, bool value) {
    configValues_[key] = value ? "true" : "false";
}

bool ConfigManager::hasSection(const std::string& section) {
    // Check if any keys start with the section name
    for (const auto& [key, value] : configValues_) {
        if (key.find(section + ".") == 0) {
            return true;
        }
    }
    return false;
}

std::map<std::string, std::string> ConfigManager::getSection(const std::string& section) {
    std::map<std::string, std::string> sectionValues;
    std::string prefix = section + ".";
    
    for (const auto& [key, value] : configValues_) {
        if (key.find(prefix) == 0) {
            std::string subKey = key.substr(prefix.length());
            sectionValues[subKey] = value;
        }
    }
    
    return sectionValues;
}

bool ConfigManager::validateConfig() {
    // Basic validation - check for required keys
    std::vector<std::string> requiredKeys = {
        "data.source",
        "model.type",
        "api.port"
    };
    
    for (const auto& key : requiredKeys) {
        if (configValues_.find(key) == configValues_.end()) {
            LOG_WARNING("Missing required config key: " + key);
            return false;
        }
    }
    
    return true;
}

std::vector<std::string> ConfigManager::getMissingRequiredKeys() {
    std::vector<std::string> missingKeys;
    std::vector<std::string> requiredKeys = {
        "data.source",
        "model.type",
        "api.port"
    };
    
    for (const auto& key : requiredKeys) {
        if (configValues_.find(key) == configValues_.end()) {
            missingKeys.push_back(key);
        }
    }
    
    return missingKeys;
}

std::string ConfigManager::trim(const std::string& str) {
    size_t start = str.find_first_not_of(" \t\n\r");
    if (start == std::string::npos) return "";
    
    size_t end = str.find_last_not_of(" \t\n\r");
    return str.substr(start, end - start + 1);
}

std::vector<std::string> ConfigManager::splitLine(const std::string& line, char delimiter) {
    std::vector<std::string> tokens;
    std::stringstream ss(line);
    std::string token;
    
    while (std::getline(ss, token, delimiter)) {
        tokens.push_back(trim(token));
    }
    
    return tokens;
}

bool ConfigManager::parseLine(const std::string& line, std::string& key, std::string& value) {
    size_t equalPos = line.find('=');
    if (equalPos == std::string::npos) {
        return false;
    }
    
    key = trim(line.substr(0, equalPos));
    value = trim(line.substr(equalPos + 1));
    
    return !key.empty();
}

} // namespace Utils
} // namespace ConsumerAI
