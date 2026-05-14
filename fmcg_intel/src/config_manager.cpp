#include "fmcg_intel/config_manager.h"

#include <fstream>
#include <sstream>
#include <iostream>
#include <csignal>

namespace fmcg {

// ═════════════════════════════════════════════════════════════════════════════
// Singleton
// ═════════════════════════════════════════════════════════════════════════════

ConfigManager& ConfigManager::instance() {
    static ConfigManager inst;
    return inst;
}

// ═════════════════════════════════════════════════════════════════════════════
// Lifecycle
// ═════════════════════════════════════════════════════════════════════════════

void ConfigManager::load(const std::string& config_path) {
    std::ifstream file(config_path);
    if (!file.is_open()) {
        throw ConfigError("ConfigManager::load: cannot open file — " + config_path);
    }

    nlohmann::json parsed;
    try {
        parsed = nlohmann::json::parse(file);
    } catch (const nlohmann::json::parse_error& e) {
        throw ConfigError(
            "ConfigManager::load: JSON parse error in " + config_path + " — " + e.what()
        );
    }

    // Swap under exclusive lock
    {
        std::unique_lock lock(mutex_);
        config_      = std::move(parsed);
        config_path_ = config_path;
    }

    reload_pending_.store(false);
    std::cout << "[ConfigManager] Loaded config from " << config_path << "\n";
}

void ConfigManager::reload() {
    // Signal-safe: just set an atomic flag.
    // The actual file I/O happens in apply_pending_reload().
    reload_pending_.store(true);
}

void ConfigManager::apply_pending_reload() {
    if (!reload_pending_.load()) return;

    std::string path;
    {
        std::shared_lock lock(mutex_);
        path = config_path_;
    }

    if (path.empty()) {
        reload_pending_.store(false);
        return;
    }

    try {
        load(path);
        std::cout << "[ConfigManager] Hot-reloaded config from " << path << "\n";
    } catch (const ConfigError& e) {
        std::cerr << "[ConfigManager] Reload FAILED — keeping previous config. "
                  << e.what() << "\n";
        reload_pending_.store(false);
    }
}

std::string ConfigManager::config_path() const {
    std::shared_lock lock(mutex_);
    return config_path_;
}

// ═════════════════════════════════════════════════════════════════════════════
// Signal Handler
// ═════════════════════════════════════════════════════════════════════════════

namespace {

void sighup_handler([[maybe_unused]] int signum) {
    // Async-signal-safe: only touches an atomic bool.
    ConfigManager::instance().reload();
}

} // anonymous namespace

void ConfigManager::install_signal_handler() {
#ifdef _WIN32
    // Windows lacks SIGHUP.  Map SIGBREAK (Ctrl+Break) as the reload trigger
    // so operators can still force a reload from the console.
    std::signal(SIGBREAK, sighup_handler);
    std::cout << "[ConfigManager] Signal handler installed (SIGBREAK → reload)\n";
#else
    struct sigaction sa{};
    sa.sa_handler = sighup_handler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = SA_RESTART;
    sigaction(SIGHUP, &sa, nullptr);
    std::cout << "[ConfigManager] Signal handler installed (SIGHUP → reload)\n";
#endif
}

// ═════════════════════════════════════════════════════════════════════════════
// Dot-notation resolver
// ═════════════════════════════════════════════════════════════════════════════

const nlohmann::json* ConfigManager::resolve(const std::string& dotted_key) const {
    // Caller must already hold at least a shared_lock on mutex_.
    const nlohmann::json* node = &config_;

    std::istringstream stream(dotted_key);
    std::string segment;

    while (std::getline(stream, segment, '.')) {
        if (!node->is_object() || !node->contains(segment)) {
            return nullptr;
        }
        node = &((*node)[segment]);
    }

    return node;
}

// ═════════════════════════════════════════════════════════════════════════════
// Typed Getters
// ═════════════════════════════════════════════════════════════════════════════

std::string ConfigManager::getString(const std::string& key,
                                     const std::string& default_val) const {
    std::shared_lock lock(mutex_);
    const auto* node = resolve(key);
    if (!node || !node->is_string()) return default_val;
    return node->get<std::string>();
}

int ConfigManager::getInt(const std::string& key, int default_val) const {
    std::shared_lock lock(mutex_);
    const auto* node = resolve(key);
    if (!node || !node->is_number_integer()) return default_val;
    return node->get<int>();
}

float ConfigManager::getFloat(const std::string& key, float default_val) const {
    std::shared_lock lock(mutex_);
    const auto* node = resolve(key);
    if (!node || !node->is_number()) return default_val;
    return node->get<float>();
}

double ConfigManager::getDouble(const std::string& key, double default_val) const {
    std::shared_lock lock(mutex_);
    const auto* node = resolve(key);
    if (!node || !node->is_number()) return default_val;
    return node->get<double>();
}

bool ConfigManager::getBool(const std::string& key, bool default_val) const {
    std::shared_lock lock(mutex_);
    const auto* node = resolve(key);
    if (!node || !node->is_boolean()) return default_val;
    return node->get<bool>();
}

bool ConfigManager::has(const std::string& key) const {
    std::shared_lock lock(mutex_);
    return resolve(key) != nullptr;
}

nlohmann::json ConfigManager::get(const std::string& key) const {
    std::shared_lock lock(mutex_);
    const auto* node = resolve(key);
    if (!node) {
        throw ConfigError("ConfigManager::get: key not found — \"" + key + "\"");
    }
    return *node; // deep copy while under the lock
}

nlohmann::json ConfigManager::snapshot() const {
    std::shared_lock lock(mutex_);
    return config_;
}

} // namespace fmcg
