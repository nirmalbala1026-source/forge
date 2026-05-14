#include <httplib.h>
#include <nlohmann/json.hpp>

#include <Eigen/Dense>

#include <atomic>
#include <chrono>
#include <csignal>
#include <cstdlib>
#include <ctime>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <memory>
#include <mutex>
#include <sstream>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

#include "fmcg_intel/analytics_engine.h"
#include "fmcg_intel/config_manager.h"
#include "fmcg_intel/csv_ingester.h"
#include "fmcg_intel/data_loader.h"
#include "fmcg_intel/db_manager.h"
#include "fmcg_intel/india_context.h"
#include "fmcg_intel/kmeans_segmenter.h"
#include "fmcg_intel/lstm_forecaster.h"
#include "fmcg_intel/model_manager.h"
#include "fmcg_intel/review_ingester.h"
#include "fmcg_intel/xgboost_wrapper.h"

using json = nlohmann::json;

namespace {

struct CliArgs {
    std::string config_path = "../data/config.json";
    std::string mode = "server";
    bool help = false;
};

struct StructuredLogger {
    std::mutex mutex;

    static std::string timestamp() {
        const auto now = std::chrono::system_clock::now();
        const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
            now.time_since_epoch()) % 1000;
        const auto time = std::chrono::system_clock::to_time_t(now);

        std::tm tm{};
#ifdef _WIN32
        gmtime_s(&tm, &time);
#else
        gmtime_r(&time, &tm);
#endif

        std::ostringstream out;
        out << std::put_time(&tm, "%Y-%m-%dT%H:%M:%S")
            << "." << std::setw(3) << std::setfill('0') << ms.count()
            << "Z";
        return out.str();
    }

    void log(const std::string& level,
             const std::string& module,
             const std::string& message,
             const json& metadata = json::object()) {
        json event = {
            {"timestamp", timestamp()},
            {"level", level},
            {"module", module},
            {"message", message},
            {"metadata", metadata.is_object() ? metadata : json::object()},
        };

        std::lock_guard<std::mutex> lock(mutex);
        std::cout << event.dump() << std::endl;
    }
};

StructuredLogger g_log;
std::atomic<bool> g_shutdown_requested{false};
std::atomic<int> g_shutdown_signal{0};
std::atomic<int> g_active_requests{0};
httplib::Server* g_server = nullptr;

void request_shutdown(int signal) {
    g_shutdown_signal.store(signal);
    g_shutdown_requested.store(true);
}

void register_signal_handlers() {
    std::signal(SIGINT, request_shutdown);
    std::signal(SIGTERM, request_shutdown);
#ifdef SIGBREAK
    std::signal(SIGBREAK, request_shutdown);
#endif
}

std::string shutdown_reason() {
    switch (g_shutdown_signal.load()) {
        case SIGINT: return "SIGINT";
        case SIGTERM: return "SIGTERM";
        case 0: return "normal_exit";
        default: return "signal_" + std::to_string(g_shutdown_signal.load());
    }
}

CliArgs parse_cli(int argc, char* argv[]) {
    CliArgs args;
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--config" && i + 1 < argc) {
            args.config_path = argv[++i];
        } else if (arg == "--mode" && i + 1 < argc) {
            args.mode = argv[++i];
        } else if (arg == "--help" || arg == "-h") {
            args.help = true;
        } else {
            throw std::invalid_argument("Unknown or incomplete CLI argument: " + arg);
        }
    }

    if (args.mode != "server" && args.mode != "ingest" && args.mode != "benchmark") {
        throw std::invalid_argument("--mode must be one of: server, ingest, benchmark");
    }
    return args;
}

void print_usage(const char* program) {
    std::cout << "Usage: " << program
              << " --config <path> --mode <server|ingest|benchmark>\n";
}

std::string join_path(const std::string& dir, const std::string& filename) {
    if (dir.empty()) return filename;
    const char last = dir.back();
    if (last == '/' || last == '\\') return dir + filename;
    return dir + "/" + filename;
}

std::string sql_escape(const std::string& value) {
    std::string out;
    out.reserve(value.size());
    for (char ch : value) {
        if (ch == '\'') out += '\'';
        out += ch;
    }
    return out;
}

std::string quote_sql(const std::string& value) {
    return "'" + sql_escape(value) + "'";
}

void flush_db(fmcg::DbManager& db) {
    db.execute("PRAGMA wal_checkpoint(FULL);");
}

struct AppContext {
    explicit AppContext(const CliArgs& args)
        : config(fmcg::ConfigManager::instance()) {
        g_log.log("INFO", "init", "ConfigManager loading", {{"path", args.config_path}});
        config.load(args.config_path);
        config.install_signal_handler();

        data_dir = config.getString("data_dir", "../data");
        model_dir = config.getString("model_dir", "../models");
        db_path = config.getString("db_path", "../data/fmcg.db");

        g_log.log("INFO", "init", "SQLiteStore opening", {{"path", db_path}});
        db = std::make_unique<fmcg::DbManager>(db_path);
        db->init_schema();

        g_log.log("INFO", "init", "IndiaContextLoader loading", {{"data_dir", data_dir}});
        india_context.load_all(data_dir);

        g_log.log("INFO", "init", "Ingester modules initializing");
        data_loader = std::make_unique<fmcg::DataLoader>(data_dir);
        csv_ingester = std::make_unique<fmcg::CSVIngester>();
        review_ingester = std::make_unique<fmcg::ReviewIngester>();

        g_log.log("INFO", "init", "AI modules initializing", {
            {"modules", json::array({"AnalyticsEngine", "ModelManager", "XGBoostWrapper",
                                     "KMeansSegmenter", "LSTMForecaster"})}
        });
        analytics = std::make_unique<fmcg::AnalyticsEngine>();
        model_manager = std::make_unique<fmcg::ModelManager>(model_dir);
        xgboost = std::make_unique<fmcg::XGBoostWrapper>();
        segmenter = std::make_unique<fmcg::KMeansSegmenter>();

        const std::string lstm_path = config.getString("models.lstm_demand_path",
            join_path(model_dir, "lstm_demand.onnx"));
        if (std::filesystem::exists(lstm_path)) {
            lstm = std::make_unique<fmcg::LSTMForecaster>(lstm_path);
            g_log.log("INFO", "init", "LSTMForecaster loaded and warmed", {{"path", lstm_path}});
        } else {
            g_log.log("WARN", "init", "LSTMForecaster model not found; skipping load",
                      {{"path", lstm_path}});
        }

        g_log.log("INFO", "init", "APIServer ready for registration");
    }

    fmcg::ConfigManager& config;
    std::string data_dir;
    std::string model_dir;
    std::string db_path;

    std::unique_ptr<fmcg::DbManager> db;
    fmcg::IndiaContextLoader india_context;
    std::unique_ptr<fmcg::DataLoader> data_loader;
    std::unique_ptr<fmcg::CSVIngester> csv_ingester;
    std::unique_ptr<fmcg::ReviewIngester> review_ingester;
    std::unique_ptr<fmcg::AnalyticsEngine> analytics;
    std::unique_ptr<fmcg::ModelManager> model_manager;
    std::unique_ptr<fmcg::XGBoostWrapper> xgboost;
    std::unique_ptr<fmcg::KMeansSegmenter> segmenter;
    std::unique_ptr<fmcg::LSTMForecaster> lstm;
};

void persist_sales(fmcg::DbManager& db, const std::vector<fmcg::SalesRecord>& records) {
    db.execute("BEGIN TRANSACTION;");
    try {
        for (const auto& record : records) {
            std::ostringstream sql;
            sql << "INSERT INTO sales (sku_id, date, units_sold, revenue, price, region, channel) VALUES ("
                << quote_sql(record.sku_id) << ", "
                << quote_sql(record.date) << ", "
                << record.units_sold << ", "
                << record.revenue << ", "
                << record.price << ", "
                << quote_sql(record.region) << ", "
                << quote_sql(record.channel) << ");";
            db.execute(sql.str());
        }
        db.execute("COMMIT;");
    } catch (...) {
        db.execute("ROLLBACK;");
        throw;
    }
}

void persist_forecasts(fmcg::DbManager& db, const std::vector<fmcg::Forecast>& forecasts) {
    db.execute("BEGIN TRANSACTION;");
    try {
        for (const auto& forecast : forecasts) {
            std::ostringstream sql;
            sql << "INSERT INTO forecasts (sku_id, target_date, predicted_units, confidence_low, confidence_high) VALUES ("
                << quote_sql(forecast.sku_id) << ", "
                << quote_sql(forecast.date) << ", "
                << forecast.predicted_units << ", "
                << forecast.confidence_low << ", "
                << forecast.confidence_high << ");";
            db.execute(sql.str());
        }
        db.execute("COMMIT;");
    } catch (...) {
        db.execute("ROLLBACK;");
        throw;
    }
}

std::vector<fmcg::Forecast> infer_forecasts(AppContext& app,
                                            const std::vector<fmcg::SalesRecord>& records,
                                            int horizon_days) {
    const Eigen::MatrixXd features = app.data_loader->to_matrix(records);
    return app.analytics->forecast_demand(features, horizon_days);
}

int run_ingest(AppContext& app) {
    const std::string sales_file = app.config.getString("ingest.sales_file", "sales.csv");
    const std::string sku_sales_file = app.config.getString("ingest.sku_sales_file", "sku_sales.csv");
    const int horizon_days = app.config.getInt("analytics.forecast_horizon_days", 7);

    g_log.log("INFO", "ingest", "Starting full ingestion cycle",
              {{"sales_file", sales_file}, {"sku_sales_file", sku_sales_file}, {"horizon_days", horizon_days}});

    const auto csv_path = join_path(app.data_dir, sku_sales_file);
    const auto raw_ingest = app.csv_ingester->ingest(csv_path);
    g_log.log("INFO", "ingest", "CSVIngester pass complete", {
        {"valid_rows", raw_ingest.rows.size()},
        {"errors", raw_ingest.errors.size()},
        {"rows_per_second", raw_ingest.rows_per_second}
    });

    const std::string reviews_dir = app.config.getString("ingest.reviews_dir",
        join_path(app.data_dir, "reviews"));
    if (std::filesystem::is_directory(reviews_dir)) {
        const auto review_result = app.review_ingester->ingest(reviews_dir);
        g_log.log("INFO", "ingest", "ReviewIngester pass complete", {
            {"reviews_dir", reviews_dir},
            {"files_processed", review_result.files_processed},
            {"records_parsed", review_result.records_parsed},
            {"records_skipped", review_result.records_skipped}
        });
    } else {
        g_log.log("WARN", "ingest", "ReviewIngester skipped; reviews directory not found",
                  {{"reviews_dir", reviews_dir}});
    }

    const auto records = app.data_loader->load_csv(sales_file);
    const Eigen::MatrixXd feature_matrix = app.data_loader->to_matrix(records);
    g_log.log("INFO", "features", "Feature extraction complete", {
        {"records", records.size()},
        {"rows", feature_matrix.rows()},
        {"cols", feature_matrix.cols()}
    });

    const auto forecasts = infer_forecasts(app, records, horizon_days);
    g_log.log("INFO", "inference", "Model inference complete", {
        {"forecast_count", forecasts.size()},
        {"engine", "AnalyticsEngine"}
    });

    persist_sales(*app.db, records);
    persist_forecasts(*app.db, forecasts);
    flush_db(*app.db);

    g_log.log("INFO", "ingest", "Ingest cycle wrote results and completed", {
        {"sales_rows", records.size()},
        {"forecast_rows", forecasts.size()}
    });
    return 0;
}

void register_routes(httplib::Server& server, AppContext& app) {
    // Mount static web files
    const std::string web_dir = app.config.getString("web_dir", "../web");
    if (std::filesystem::is_directory(web_dir)) {
        server.set_base_dir(web_dir);
        g_log.log("INFO", "server", "Static web files mounted", {{"path", web_dir}});
    } else {
        g_log.log("WARN", "server", "Web directory not found, static serving disabled",
                  {{"path", web_dir}});
    }

    server.set_pre_routing_handler([&](const httplib::Request&, httplib::Response& res) {
        app.config.apply_pending_reload();
        res.set_header("Access-Control-Allow-Origin", "*");
        res.set_header("Access-Control-Allow-Methods", "GET, POST, OPTIONS");
        res.set_header("Access-Control-Allow-Headers", "Content-Type");
        return httplib::Server::HandlerResponse::Unhandled;
    });

    auto tracked = [](auto handler) {
        return [handler](const httplib::Request& req, httplib::Response& res) {
            struct ActiveRequestGuard {
                ActiveRequestGuard() { g_active_requests.fetch_add(1); }
                ~ActiveRequestGuard() { g_active_requests.fetch_sub(1); }
            } guard;
            handler(req, res);
        };
    };

    auto health_handler = tracked([&](const httplib::Request&, httplib::Response& res) {
        res.set_content(json{
            {"status", "ok"},
            {"service", "fmcg_intel"},
            {"mode", "server"},
            {"active_requests", g_active_requests.load()}
        }.dump(), "application/json");
    });
    server.Get("/api/health", health_handler);
    server.Get("/api/v1/health", health_handler);

    server.Get("/api/config", tracked([&](const httplib::Request&, httplib::Response& res) {
        res.set_content(app.config.snapshot().dump(2), "application/json");
    }));

    server.Post("/api/config/reload", tracked([&](const httplib::Request&, httplib::Response& res) {
        try {
            app.config.load(app.config.config_path());
            res.set_content(json{{"status", "reloaded"}, {"path", app.config.config_path()}}.dump(),
                            "application/json");
        } catch (const std::exception& ex) {
            res.status = 500;
            res.set_content(json{{"error", ex.what()}}.dump(), "application/json");
        }
    }));

    server.Get("/api/forecast", tracked([&](const httplib::Request& req, httplib::Response& res) {
        try {
            int days = app.config.getInt("analytics.forecast_horizon_days", 7);
            if (req.has_param("days")) {
                days = std::stoi(req.get_param_value("days"));
            }
            const auto records = app.data_loader->load_csv("sales.csv");
            const auto forecasts = infer_forecasts(app, records, days);

            json payload = json::array();
            for (const auto& forecast : forecasts) {
                payload.push_back({
                    {"sku_id", forecast.sku_id},
                    {"date", forecast.date},
                    {"predicted_units", forecast.predicted_units},
                    {"confidence_low", forecast.confidence_low},
                    {"confidence_high", forecast.confidence_high}
                });
            }
            res.set_content(json{{"forecasts", payload}}.dump(), "application/json");
        } catch (const std::exception& ex) {
            res.status = 500;
            res.set_content(json{{"error", ex.what()}}.dump(), "application/json");
        }
    }));

    server.Get("/api/anomalies", tracked([&](const httplib::Request&, httplib::Response& res) {
        try {
            const double z = app.config.getDouble("analytics.anomaly_z_threshold", 2.5);
            const auto records = app.data_loader->load_csv("sales.csv");
            const auto matrix = app.data_loader->to_matrix(records);
            const auto indices = app.analytics->detect_anomalies(matrix.col(0), z);

            json payload = json::array();
            for (int index : indices) {
                payload.push_back({
                    {"index", index},
                    {"sku_id", records[static_cast<std::size_t>(index)].sku_id},
                    {"date", records[static_cast<std::size_t>(index)].date},
                    {"units", records[static_cast<std::size_t>(index)].units_sold}
                });
            }
            res.set_content(json{{"anomalies", payload}}.dump(), "application/json");
        } catch (const std::exception& ex) {
            res.status = 500;
            res.set_content(json{{"error", ex.what()}}.dump(), "application/json");
        }
    }));
}

void drain_and_shutdown(AppContext& app, httplib::Server* server) {
    const auto reason = shutdown_reason();
    g_log.log("INFO", "shutdown", "Graceful shutdown started", {
        {"reason", reason},
        {"active_requests", g_active_requests.load()}
    });

    if (server) {
        server->stop();
    }

    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(10);
    while (g_active_requests.load() > 0 && std::chrono::steady_clock::now() < deadline) {
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }

    flush_db(*app.db);
    g_log.log("INFO", "shutdown", "Database flushed", {{"db_path", app.db_path}});
    g_log.log("INFO", "shutdown", "Graceful shutdown complete", {
        {"reason", reason},
        {"remaining_active_requests", g_active_requests.load()}
    });
}

int run_server(AppContext& app) {
    httplib::Server server;
    g_server = &server;
    register_routes(server, app);

    const std::string host = app.config.getString("server.host", "0.0.0.0");
    const int port = app.config.getInt("api_port", 8080);

    std::thread shutdown_watcher([&]() {
        while (!g_shutdown_requested.load()) {
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
        if (g_server) {
            g_server->stop();
        }
    });

    g_log.log("INFO", "server", "HTTP server entering blocking accept loop",
              {{"host", host}, {"port", port}});
    const bool ok = server.listen(host, port);

    g_shutdown_requested.store(true);
    if (shutdown_watcher.joinable()) {
        shutdown_watcher.join();
    }

    drain_and_shutdown(app, &server);
    g_server = nullptr;

    if (!ok && g_shutdown_signal.load() == 0) {
        g_log.log("ERROR", "server", "HTTP server failed to listen", {{"host", host}, {"port", port}});
        return 1;
    }
    return 0;
}

int run_benchmark(AppContext& app) {
    const auto start = std::chrono::steady_clock::now();
    const std::string sales_file = app.config.getString("benchmark.sales_file", "sales.csv");

    const auto records = app.data_loader->load_csv(sales_file);
    const auto matrix = app.data_loader->to_matrix(records);
    const auto forecasts = app.analytics->forecast_demand(matrix, 7);

    const auto elapsed_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now() - start).count();

    g_log.log("INFO", "benchmark", "Benchmark complete", {
        {"sales_file", sales_file},
        {"records", records.size()},
        {"forecast_count", forecasts.size()},
        {"elapsed_ms", elapsed_ms}
    });
    return 0;
}

} // namespace

int main(int argc, char* argv[]) {
    try {
        const CliArgs args = parse_cli(argc, argv);
        if (args.help) {
            print_usage(argv[0]);
            return 0;
        }

        register_signal_handlers();
        g_log.log("INFO", "main", "fmcg_intel starting", {
            {"config", args.config_path},
            {"mode", args.mode}
        });

        AppContext app(args);

        int exit_code = 0;
        try {
            if (args.mode == "ingest") {
                exit_code = run_ingest(app);
                drain_and_shutdown(app, nullptr);
            } else if (args.mode == "server") {
                exit_code = run_server(app);
            } else {
                exit_code = run_benchmark(app);
                drain_and_shutdown(app, nullptr);
            }
        } catch (const std::exception& ex) {
            g_log.log("ERROR", "main", "Runtime error after initialization", {{"error", ex.what()}});
            drain_and_shutdown(app, g_server);
            return 1;
        }

        g_log.log("INFO", "main", "fmcg_intel exiting", {
            {"exit_code", exit_code},
            {"shutdown_reason", shutdown_reason()}
        });
        return exit_code;
    } catch (const std::exception& ex) {
        g_log.log("ERROR", "main", "Fatal startup/runtime error", {{"error", ex.what()}});
        return 1;
    }
}
