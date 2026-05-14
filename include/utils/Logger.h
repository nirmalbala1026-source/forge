#pragma once

#include <string>
#include <fstream>
#include <mutex>
#include <memory>
#include <chrono>
#include <iomanip>
#include <sstream>

namespace ConsumerAI {
namespace Utils {

enum class LogLevel {
    DEBUG,
    INFO,
    WARNING,
    ERROR,
    CRITICAL
};

class Logger {
public:
    static Logger& getInstance();
    
    // Logging methods
    void log(LogLevel level, const std::string& message);
    void debug(const std::string& message);
    void info(const std::string& message);
    void warning(const std::string& message);
    void error(const std::string& message);
    void critical(const std::string& message);
    
    // Configuration
    void setLogFile(const std::string& filePath);
    void setLogLevel(LogLevel level);
    void enableConsoleOutput(bool enable);
    void enableFileOutput(bool enable);
    
    // Flush logs
    void flush();

private:
    Logger();
    ~Logger();
    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;
    
    std::string getCurrentTimestamp();
    std::string levelToString(LogLevel level);
    
    std::ofstream logFile_;
    std::mutex logMutex_;
    LogLevel currentLevel_;
    bool consoleOutput_;
    bool fileOutput_;
    std::string logFilePath_;
};

// Macro for convenient logging
#define LOG_DEBUG(msg) ConsumerAI::Utils::Logger::getInstance().debug(msg)
#define LOG_INFO(msg) ConsumerAI::Utils::Logger::getInstance().info(msg)
#define LOG_WARNING(msg) ConsumerAI::Utils::Logger::getInstance().warning(msg)
#define LOG_ERROR(msg) ConsumerAI::Utils::Logger::getInstance().error(msg)
#define LOG_CRITICAL(msg) ConsumerAI::Utils::Logger::getInstance().critical(msg)

} // namespace Utils
} // namespace ConsumerAI
