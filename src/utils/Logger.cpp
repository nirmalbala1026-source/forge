#include "utils/Logger.h"
#include <iostream>
#include <iomanip>

namespace ConsumerAI {
namespace Utils {

Logger& Logger::getInstance() {
    static Logger instance;
    return instance;
}

Logger::Logger() 
    : currentLevel_(LogLevel::INFO), consoleOutput_(true), fileOutput_(false) {
}

Logger::~Logger() {
    if (logFile_.is_open()) {
        logFile_.close();
    }
}

void Logger::log(LogLevel level, const std::string& message) {
    if (level < currentLevel_) {
        return;
    }
    
    std::lock_guard<std::mutex> lock(logMutex_);
    
    std::string logMessage = getCurrentTimestamp() + " [" + 
                            levelToString(level) + "] " + message;
    
    if (consoleOutput_) {
        std::cout << logMessage << std::endl;
    }
    
    if (fileOutput_ && logFile_.is_open()) {
        logFile_ << logMessage << std::endl;
    }
}

void Logger::debug(const std::string& message) {
    log(LogLevel::DEBUG, message);
}

void Logger::info(const std::string& message) {
    log(LogLevel::INFO, message);
}

void Logger::warning(const std::string& message) {
    log(LogLevel::WARNING, message);
}

void Logger::error(const std::string& message) {
    log(LogLevel::ERROR, message);
}

void Logger::critical(const std::string& message) {
    log(LogLevel::CRITICAL, message);
}

void Logger::setLogFile(const std::string& filePath) {
    std::lock_guard<std::mutex> lock(logMutex_);
    
    if (logFile_.is_open()) {
        logFile_.close();
    }
    
    logFile_.open(filePath, std::ios::app);
    logFilePath_ = filePath;
    fileOutput_ = true;
}

void Logger::setLogLevel(LogLevel level) {
    currentLevel_ = level;
}

void Logger::enableConsoleOutput(bool enable) {
    consoleOutput_ = enable;
}

void Logger::enableFileOutput(bool enable) {
    fileOutput_ = enable;
}

void Logger::flush() {
    std::lock_guard<std::mutex> lock(logMutex_);
    
    if (consoleOutput_) {
        std::cout << std::flush;
    }
    
    if (fileOutput_ && logFile_.is_open()) {
        logFile_ << std::flush;
    }
}

std::string Logger::getCurrentTimestamp() {
    auto now = std::chrono::system_clock::now();
    auto time = std::chrono::system_clock::to_time_t(now);
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        now.time_since_epoch()) % 1000;
    
    std::stringstream ss;
    ss << std::put_time(std::localtime(&time), "%Y-%m-%d %H:%M:%S");
    ss << '.' << std::setfill('0') << std::setw(3) << ms.count();
    
    return ss.str();
}

std::string Logger::levelToString(LogLevel level) {
    switch (level) {
        case LogLevel::DEBUG: return "DEBUG";
        case LogLevel::INFO: return "INFO";
        case LogLevel::WARNING: return "WARNING";
        case LogLevel::ERROR: return "ERROR";
        case LogLevel::CRITICAL: return "CRITICAL";
        default: return "UNKNOWN";
    }
}

} // namespace Utils
} // namespace ConsumerAI
