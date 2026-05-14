#include "fmcg_intel/lstm_forecaster.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <functional>
#include <sstream>
#include <stdexcept>

namespace fmcg {
namespace {

constexpr int kLstmLookback = 30;
constexpr int kLstmFeatureCount = 8;

int parse_int(const std::string& value, std::size_t pos, std::size_t len, int fallback) {
    if (value.size() < pos + len) return fallback;
    try {
        return std::stoi(value.substr(pos, len));
    } catch (...) {
        return fallback;
    }
}

int day_of_week(int year, int month, int day) {
    if (month < 3) {
        month += 12;
        --year;
    }
    const int k = year % 100;
    const int j = year / 100;
    const int h = (day + (13 * (month + 1)) / 5 + k + k / 4 + j / 4 + 5 * j) % 7;
    return (h + 6) % 7; // 0=Sunday
}

float stable_bucket(const std::string& value, std::uint32_t buckets = 1024) {
    if (value.empty()) return 0.0f;
    const auto hash = static_cast<std::uint32_t>(std::hash<std::string>{}(value));
    return static_cast<float>(hash % buckets) / static_cast<float>(buckets - 1);
}

std::array<float, kLstmFeatureCount> features_from_record(const SalesRecord& record) {
    const int year = parse_int(record.date, 0, 4, 1970);
    const int month = parse_int(record.date, 5, 2, 1);
    const int day = parse_int(record.date, 8, 2, 1);

    return {
        static_cast<float>(record.units_sold),
        static_cast<float>(record.revenue),
        static_cast<float>(record.price),
        static_cast<float>(day_of_week(year, month, day)) / 6.0f,
        static_cast<float>(day) / 31.0f,
        static_cast<float>(month) / 12.0f,
        stable_bucket(record.region),
        stable_bucket(record.channel),
    };
}

std::string ort_string(Ort::AllocatedStringPtr value) {
    return value ? std::string(value.get()) : std::string{};
}

#ifdef _WIN32
std::wstring ort_model_path(const std::string& path) {
    return std::wstring(path.begin(), path.end());
}
#else
std::string ort_model_path(const std::string& path) {
    return path;
}
#endif

} // namespace

LSTMForecaster::LSTMForecaster(const std::string& model_path)
    : env_(ORT_LOGGING_LEVEL_WARNING, "fmcg_lstm_forecaster"),
      model_path_(model_path) {
    session_options_.SetIntraOpNumThreads(1);
    session_options_.SetGraphOptimizationLevel(GraphOptimizationLevel::ORT_ENABLE_EXTENDED);

    initializeModelMetadata();
    warmUp();
}

LSTMForecaster::LSTMForecaster(const std::string& model_path,
                               std::vector<SalesRecord> history)
    : LSTMForecaster(model_path) {
    setHistory(std::move(history));
}

void LSTMForecaster::setHistory(std::vector<SalesRecord> history) {
    std::sort(history.begin(), history.end(), [](const auto& a, const auto& b) {
        if (a.sku_id != b.sku_id) return a.sku_id < b.sku_id;
        if (a.region != b.region) return a.region < b.region;
        return a.date < b.date;
    });

    std::lock_guard<std::mutex> lock(history_mutex_);
    history_ = std::move(history);
}

Ort::Value LSTMForecaster::prepareSequence(const std::vector<SalesRecord>& records,
                                           int lookback) const {
    if (lookback <= 0) {
        throw std::invalid_argument("LSTMForecaster: lookback must be positive");
    }

    std::array<int64_t, 3> shape = {
        1,
        static_cast<int64_t>(lookback),
        kLstmFeatureCount,
    };

    Ort::AllocatorWithDefaultOptions allocator;
    Ort::Value tensor = Ort::Value::CreateTensor<float>(
        allocator,
        shape.data(),
        shape.size());

    float* data = tensor.GetTensorMutableData<float>();
    std::fill(data, data + lookback * kLstmFeatureCount, 0.0f);

    std::vector<SalesRecord> sorted = records;
    std::sort(sorted.begin(), sorted.end(), [](const auto& a, const auto& b) {
        return a.date < b.date;
    });

    const int available = static_cast<int>(sorted.size());
    const int copy_count = std::min(lookback, available);
    const int source_start = available - copy_count;
    const int target_start = lookback - copy_count;

    for (int i = 0; i < copy_count; ++i) {
        const auto features = features_from_record(sorted[source_start + i]);
        const int target_row = target_start + i;
        for (int feature = 0; feature < kLstmFeatureCount; ++feature) {
            data[target_row * kLstmFeatureCount + feature] = features[feature];
        }
    }

    return tensor;
}

std::vector<float> LSTMForecaster::forecast(const std::string& pincode,
                                            const std::string& sku_id,
                                            int horizon_days) const {
    if (horizon_days <= 0) {
        return {};
    }

    auto records = historyFor(pincode, sku_id);
    if (records.empty()) {
        std::ostringstream oss;
        oss << "LSTMForecaster: no history for pincode=" << pincode
            << ", sku_id=" << sku_id;
        throw std::runtime_error(oss.str());
    }

    Ort::Value input = prepareSequence(records, kLstmLookback);
    Ort::Session& session = sessionForCurrentThread();

    const char* input_names[] = {input_name_.c_str()};
    const char* output_names[] = {output_name_.c_str()};

    auto outputs = session.Run(
        Ort::RunOptions{nullptr},
        input_names,
        &input,
        1,
        output_names,
        1);

    if (outputs.empty() || !outputs[0].IsTensor()) {
        throw std::runtime_error("LSTMForecaster: ONNX model returned no tensor output");
    }

    auto info = outputs[0].GetTensorTypeAndShapeInfo();
    const std::size_t output_count = info.GetElementCount();
    const float* raw = outputs[0].GetTensorData<float>();

    std::vector<float> result;
    result.reserve(static_cast<std::size_t>(horizon_days));
    for (std::size_t i = 0; i < output_count && result.size() < static_cast<std::size_t>(horizon_days); ++i) {
        result.push_back(raw[i]);
    }

    if (result.size() < static_cast<std::size_t>(horizon_days)) {
        const float fill = result.empty() ? 0.0f : result.back();
        result.resize(static_cast<std::size_t>(horizon_days), fill);
    }

    return result;
}

std::unique_ptr<Ort::Session> LSTMForecaster::createSession() const {
    const auto path = ort_model_path(model_path_);
    return std::make_unique<Ort::Session>(env_, path.c_str(), session_options_);
}

Ort::Session& LSTMForecaster::sessionForCurrentThread() const {
    const auto thread_id = std::this_thread::get_id();
    std::lock_guard<std::mutex> lock(session_mutex_);

    auto it = sessions_.find(thread_id);
    if (it == sessions_.end()) {
        it = sessions_.emplace(thread_id, createSession()).first;
    }

    return *it->second;
}

void LSTMForecaster::initializeModelMetadata() {
    auto session = createSession();
    Ort::AllocatorWithDefaultOptions allocator;

    if (session->GetInputCount() == 0 || session->GetOutputCount() == 0) {
        throw std::runtime_error("LSTMForecaster: ONNX model must have at least one input and one output");
    }

    input_name_ = ort_string(session->GetInputNameAllocated(0, allocator));
    output_name_ = ort_string(session->GetOutputNameAllocated(0, allocator));

    std::lock_guard<std::mutex> lock(session_mutex_);
    sessions_[std::this_thread::get_id()] = std::move(session);
}

void LSTMForecaster::warmUp() {
    std::array<int64_t, 3> shape = {1, kLstmLookback, kLstmFeatureCount};
    Ort::AllocatorWithDefaultOptions allocator;
    Ort::Value dummy = Ort::Value::CreateTensor<float>(
        allocator,
        shape.data(),
        shape.size());

    float* data = dummy.GetTensorMutableData<float>();
    std::fill(data, data + kLstmLookback * kLstmFeatureCount, 0.0f);

    Ort::Session& session = sessionForCurrentThread();
    const char* input_names[] = {input_name_.c_str()};
    const char* output_names[] = {output_name_.c_str()};

    (void)session.Run(
        Ort::RunOptions{nullptr},
        input_names,
        &dummy,
        1,
        output_names,
        1);
}

std::vector<SalesRecord> LSTMForecaster::historyFor(const std::string& pincode,
                                                    const std::string& sku_id) const {
    std::vector<SalesRecord> records;

    std::lock_guard<std::mutex> lock(history_mutex_);
    for (const auto& record : history_) {
        if (record.sku_id == sku_id && record.region == pincode) {
            records.push_back(record);
        }
    }

    std::sort(records.begin(), records.end(), [](const auto& a, const auto& b) {
        return a.date < b.date;
    });

    return records;
}

} // namespace fmcg
