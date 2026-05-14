#pragma once

#include <string>
#include <map>
#include <fstream>
#include <memory>

namespace ConsumerAI {
namespace Utils {

class ConfigManager {
public:
    static ConfigManager& getInstance();
    
    // Configuration loading
    bool loadConfig(const std::string& configPath);
    bool saveConfig(const std::string& configPath);
    
    // Value access
    std::string getString(const std::string& key, 
                         const std::string& defaultValue = "");
    int getInt(const std::string& key, int defaultValue = 0);
    double getDouble(const std::string& key, double defaultValue = 0.0);
    bool getBool(const std::string& key, bool defaultValue = false);
    
    // Value setting
    void setString(const std::string& key, const std::string& value);
    void setInt(const std::string& key, int value);
    void setDouble(const std::string& key, double value);
    void setBool(const std::string& key, bool value);
    
    // Section management
    bool hasSection(const std::string& section);
    std::map<std::string, std::string> getSection(const std::string& section);
    
    // Validation
    bool validateConfig();
    std::vector<std::string> getMissingRequiredKeys();

private:
    ConfigManager();
    ~ConfigManager();
    ConfigManager(const ConfigManager&) = delete;
    ConfigManager& operator=(const ConfigManager&) = delete;
    
    std::map<std::string, std::string> configValues_;
    std::string configPath_;
    
    std::string trim(const std::string& str);
    std::vector<std::string> splitLine(const std::string& line, char delimiter);
    bool parseLine(const std::string& line, std::string& key, std::string& value);
};

} // namespace Utils
} // namespace ConsumerAI
