#pragma once

/**
 * @file  config_manager.h
 * @brief Thread-safe, hot-reloadable JSON configuration manager.
 *
 * Features:
 *   • Reads a JSON config file at startup
 *   • Typed getters: getString / getInt / getFloat / getDouble / getBool / getVector<T>
 *   • Nested key access via dot notation  →  config.getString("db.host")
 *   • Hot-reload on SIGHUP (POSIX) or manual reload() call (all platforms)
 *   • Thread-safe reads via std::shared_mutex (multiple concurrent readers)
 *
 * Usage:
 *   auto& cfg = fmcg::ConfigManager::instance();
 *   cfg.load("config.json");
 *   cfg.install_signal_handler();   // enables SIGHUP reload
 *   int port = cfg.getInt("api_port", 8080);
 */

#include <string>
#include <vector>
#include <shared_mutex>
#include <stdexcept>
#include <atomic>
#include <nlohmann/json.hpp>

namespace fmcg {

/**
 * @brief Exception thrown for configuration access errors.
 */
class ConfigError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

/**
 * @brief Singleton, thread-safe configuration manager with SIGHUP hot-reload.
 */
class ConfigManager {
public:
    // ── Singleton Access ─────────────────────────────────────────────────────

    /// Return the process-wide singleton instance.
    static ConfigManager& instance();

    // Non-copyable, non-movable
    ConfigManager(const ConfigManager&)            = delete;
    ConfigManager& operator=(const ConfigManager&) = delete;
    ConfigManager(ConfigManager&&)                 = delete;
    ConfigManager& operator=(ConfigManager&&)      = delete;

    // ── Lifecycle ────────────────────────────────────────────────────────────

    /// Load (or reload) configuration from a JSON file on disk.
    /// @throws ConfigError if the file cannot be opened or parsed.
    void load(const std::string& config_path);

    /// Re-read the most recently loaded file.  Safe to call from a signal
    /// handler context (sets an atomic flag; actual I/O happens lazily or
    /// can be forced with `apply_pending_reload()`).
    void reload();

    /// If a reload was requested (e.g. via SIGHUP), perform the actual I/O
    /// now.  Call this periodically from your main loop / request handler.
    void apply_pending_reload();

    /// Install a platform signal handler so that SIGHUP triggers reload().
    /// On Windows this installs a handler for SIGINT-adjacent console events;
    /// the primary reload mechanism on Windows is the explicit reload() call.
    static void install_signal_handler();

    /// Return the path of the currently loaded config file.
    std::string config_path() const;

    // ── Typed Getters ────────────────────────────────────────────────────────
    // All getters accept dot-separated keys for nested access.
    // Example: getString("server.ssl.cert_path")

    /// Retrieve a string value.
    std::string getString(const std::string& key,
                          const std::string& default_val = "") const;

    /// Retrieve an integer value.
    int getInt(const std::string& key, int default_val = 0) const;

    /// Retrieve a float value.
    float getFloat(const std::string& key, float default_val = 0.0f) const;

    /// Retrieve a double value.
    double getDouble(const std::string& key, double default_val = 0.0) const;

    /// Retrieve a boolean value.
    bool getBool(const std::string& key, bool default_val = false) const;

    /// Retrieve a vector of T (the JSON value must be an array).
    template <typename T>
    std::vector<T> getVector(const std::string& key) const;

    /// Check whether a key exists in the current configuration.
    bool has(const std::string& key) const;

    /// Return the raw nlohmann::json node at the given dotted key.
    /// @throws ConfigError if the key does not exist.
    nlohmann::json get(const std::string& key) const;

    /// Return the entire config tree (snapshot copy — thread-safe).
    nlohmann::json snapshot() const;

private:
    ConfigManager() = default;

    /// Walk `dotted_key` through the JSON tree ("a.b.c" → j["a"]["b"]["c"]).
    /// Returns a pointer to the node, or nullptr if any segment is missing.
    const nlohmann::json* resolve(const std::string& dotted_key) const;

    mutable std::shared_mutex mutex_;
    nlohmann::json            config_;
    std::string               config_path_;
    std::atomic<bool>         reload_pending_{false};
};

// ═════════════════════════════════════════════════════════════════════════════
// Template implementation (must live in the header)
// ═════════════════════════════════════════════════════════════════════════════

template <typename T>
std::vector<T> ConfigManager::getVector(const std::string& key) const {
    std::shared_lock lock(mutex_);
    const auto* node = resolve(key);
    if (!node || !node->is_array()) {
        return {};
    }
    std::vector<T> result;
    result.reserve(node->size());
    for (const auto& elem : *node) {
        result.push_back(elem.get<T>());
    }
    return result;
}

} // namespace fmcg
