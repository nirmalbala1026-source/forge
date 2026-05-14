#pragma once

#include "fmcg_intel/data_loader.h"

#include <onnxruntime_cxx_api.h>

#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>

namespace fmcg {

class LSTMForecaster {
public:
    explicit LSTMForecaster(const std::string& model_path = "lstm_demand.onnx");
    LSTMForecaster(const std::string& model_path, std::vector<SalesRecord> history);

    LSTMForecaster(const LSTMForecaster&) = delete;
    LSTMForecaster& operator=(const LSTMForecaster&) = delete;

    void setHistory(std::vector<SalesRecord> history);

    Ort::Value prepareSequence(const std::vector<SalesRecord>& records,
                               int lookback = 30) const;

    std::vector<float> forecast(const std::string& pincode,
                                const std::string& sku_id,
                                int horizon_days = 7) const;

private:
    Ort::Env env_;
    Ort::SessionOptions session_options_;
    std::string model_path_;
    std::string input_name_;
    std::string output_name_;

    mutable std::mutex session_mutex_;
    mutable std::unordered_map<std::thread::id, std::unique_ptr<Ort::Session>> sessions_;

    mutable std::mutex history_mutex_;
    std::vector<SalesRecord> history_;

    std::unique_ptr<Ort::Session> createSession() const;
    Ort::Session& sessionForCurrentThread() const;
    void initializeModelMetadata();
    void warmUp();

    std::vector<SalesRecord> historyFor(const std::string& pincode,
                                        const std::string& sku_id) const;
};

} // namespace fmcg
