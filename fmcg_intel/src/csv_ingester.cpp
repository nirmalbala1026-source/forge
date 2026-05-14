#include "fmcg_intel/csv_ingester.h"

#include <algorithm>
#include <chrono>
#include <cstring>
#include <fstream>
#include <iostream>
#include <sstream>

// ── Platform-specific mmap includes ──────────────────────────────────────────
#ifdef _WIN32
#   ifndef WIN32_LEAN_AND_MEAN
#       define WIN32_LEAN_AND_MEAN
#   endif
#   include <windows.h>
#else
#   include <fcntl.h>
#   include <sys/mman.h>
#   include <sys/stat.h>
#   include <unistd.h>
#endif

namespace fmcg {

// ═════════════════════════════════════════════════════════════════════════════
// Tier helpers
// ═════════════════════════════════════════════════════════════════════════════

const char* tier_to_string(Tier t) {
    switch (t) {
        case Tier::T1:    return "1";
        case Tier::T2:    return "2";
        case Tier::T3:    return "3";
        case Tier::Rural: return "rural";
    }
    return "unknown";
}

bool parse_tier(std::string_view sv, Tier& out) {
    if (sv == "1")     { out = Tier::T1;    return true; }
    if (sv == "2")     { out = Tier::T2;    return true; }
    if (sv == "3")     { out = Tier::T3;    return true; }
    if (sv == "rural") { out = Tier::Rural; return true; }
    if (sv == "Rural") { out = Tier::Rural; return true; }
    if (sv == "RURAL") { out = Tier::Rural; return true; }
    return false;
}

// ═════════════════════════════════════════════════════════════════════════════
// MappedFile — Cross-platform memory-mapped I/O
// ═════════════════════════════════════════════════════════════════════════════

MappedFile::~MappedFile() { close(); }

MappedFile::MappedFile(MappedFile&& o) noexcept
    : data_(o.data_), size_(o.size_)
#ifdef _WIN32
    , file_handle_(o.file_handle_), mapping_handle_(o.mapping_handle_)
#else
    , fd_(o.fd_)
#endif
{
    o.data_ = nullptr;
    o.size_ = 0;
#ifdef _WIN32
    o.file_handle_    = nullptr;
    o.mapping_handle_ = nullptr;
#else
    o.fd_ = -1;
#endif
}

MappedFile& MappedFile::operator=(MappedFile&& o) noexcept {
    if (this != &o) {
        close();
        data_ = o.data_;  size_ = o.size_;
#ifdef _WIN32
        file_handle_    = o.file_handle_;
        mapping_handle_ = o.mapping_handle_;
        o.file_handle_    = nullptr;
        o.mapping_handle_ = nullptr;
#else
        fd_ = o.fd_;
        o.fd_ = -1;
#endif
        o.data_ = nullptr;
        o.size_ = 0;
    }
    return *this;
}

#ifdef _WIN32
// ── Windows: CreateFileMapping / MapViewOfFile ──────────────────────────────

bool MappedFile::open(const std::string& path) {
    close();

    file_handle_ = CreateFileA(
        path.c_str(), GENERIC_READ, FILE_SHARE_READ,
        nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr
    );
    if (file_handle_ == INVALID_HANDLE_VALUE) {
        file_handle_ = nullptr;
        return false;
    }

    LARGE_INTEGER file_size;
    if (!GetFileSizeEx(file_handle_, &file_size)) {
        CloseHandle(file_handle_);
        file_handle_ = nullptr;
        return false;
    }
    size_ = static_cast<std::size_t>(file_size.QuadPart);

    if (size_ == 0) {
        CloseHandle(file_handle_);
        file_handle_ = nullptr;
        return false;
    }

    mapping_handle_ = CreateFileMappingA(
        file_handle_, nullptr, PAGE_READONLY, 0, 0, nullptr
    );
    if (!mapping_handle_) {
        CloseHandle(file_handle_);
        file_handle_ = nullptr;
        return false;
    }

    data_ = static_cast<const char*>(
        MapViewOfFile(mapping_handle_, FILE_MAP_READ, 0, 0, 0)
    );
    if (!data_) {
        CloseHandle(mapping_handle_);
        CloseHandle(file_handle_);
        mapping_handle_ = nullptr;
        file_handle_    = nullptr;
        size_ = 0;
        return false;
    }

    return true;
}

void MappedFile::close() {
    if (data_) {
        UnmapViewOfFile(data_);
        data_ = nullptr;
    }
    if (mapping_handle_) {
        CloseHandle(mapping_handle_);
        mapping_handle_ = nullptr;
    }
    if (file_handle_) {
        CloseHandle(file_handle_);
        file_handle_ = nullptr;
    }
    size_ = 0;
}

#else
// ── POSIX: mmap() ──────────────────────────────────────────────────────────

bool MappedFile::open(const std::string& path) {
    close();

    fd_ = ::open(path.c_str(), O_RDONLY);
    if (fd_ < 0) return false;

    struct stat st{};
    if (fstat(fd_, &st) != 0 || st.st_size == 0) {
        ::close(fd_);
        fd_ = -1;
        return false;
    }
    size_ = static_cast<std::size_t>(st.st_size);

    void* addr = mmap(nullptr, size_, PROT_READ, MAP_PRIVATE, fd_, 0);
    if (addr == MAP_FAILED) {
        ::close(fd_);
        fd_ = -1;
        size_ = 0;
        return false;
    }

    data_ = static_cast<const char*>(addr);

    // Advise the kernel we'll read sequentially — important for >1GB files
    madvise(const_cast<void*>(static_cast<const void*>(data_)),
            size_, MADV_SEQUENTIAL);

    return true;
}

void MappedFile::close() {
    if (data_) {
        munmap(const_cast<void*>(static_cast<const void*>(data_)), size_);
        data_ = nullptr;
    }
    if (fd_ >= 0) {
        ::close(fd_);
        fd_ = -1;
    }
    size_ = 0;
}

#endif // _WIN32

// ═════════════════════════════════════════════════════════════════════════════
// Fast Parsers
// ═════════════════════════════════════════════════════════════════════════════

bool CSVIngester::parse_double(std::string_view sv, double& out) {
    if (sv.empty()) return false;

    const char* p   = sv.data();
    const char* end = p + sv.size();

    double sign = 1.0;
    if (*p == '-') { sign = -1.0; ++p; }
    else if (*p == '+') { ++p; }

    if (p == end) return false;

    double integer_part = 0.0;
    bool has_digits = false;

    while (p < end && *p >= '0' && *p <= '9') {
        integer_part = integer_part * 10.0 + (*p - '0');
        ++p;
        has_digits = true;
    }

    double frac_part = 0.0;
    if (p < end && *p == '.') {
        ++p;
        double divisor = 10.0;
        while (p < end && *p >= '0' && *p <= '9') {
            frac_part += (*p - '0') / divisor;
            divisor *= 10.0;
            ++p;
            has_digits = true;
        }
    }

    if (!has_digits) return false;
    if (p != end) return false;   // trailing garbage

    out = sign * (integer_part + frac_part);
    return true;
}

bool CSVIngester::parse_nonneg_double(std::string_view sv, double& out) {
    if (!parse_double(sv, out)) return false;
    return out >= 0.0;
}

// ═════════════════════════════════════════════════════════════════════════════
// Date Validation — YYYY-MM-DD
// ═════════════════════════════════════════════════════════════════════════════

bool CSVIngester::validate_date(std::string_view sv) {
    // Exact format: "YYYY-MM-DD"  (length 10)
    if (sv.size() != 10) return false;

    // Check separator positions
    if (sv[4] != '-' || sv[7] != '-') return false;

    // All other positions must be digits
    auto is_digit = [](char c) { return c >= '0' && c <= '9'; };
    for (int i : {0,1,2,3, 5,6, 8,9}) {
        if (!is_digit(sv[i])) return false;
    }

    // Extract numeric components
    int year  = (sv[0]-'0')*1000 + (sv[1]-'0')*100 + (sv[2]-'0')*10 + (sv[3]-'0');
    int month = (sv[5]-'0')*10   + (sv[6]-'0');
    int day   = (sv[8]-'0')*10   + (sv[9]-'0');

    if (month < 1 || month > 12) return false;
    if (day   < 1)               return false;

    // Days-per-month table (handle leap years)
    static const int days_in_month[] = {
        0, 31,28,31,30,31,30,31,31,30,31,30,31
    };
    int max_day = days_in_month[month];

    if (month == 2) {
        bool leap = (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
        if (leap) max_day = 29;
    }

    return day <= max_day;
}

// ═════════════════════════════════════════════════════════════════════════════
// Utility
// ═════════════════════════════════════════════════════════════════════════════

void CSVIngester::sv_to_buf(std::string_view sv, char* buf, std::size_t buf_size) {
    std::size_t n = std::min(sv.size(), buf_size - 1);
    std::memcpy(buf, sv.data(), n);
    buf[n] = '\0';
}

// ═════════════════════════════════════════════════════════════════════════════
// Line Parser
// ═════════════════════════════════════════════════════════════════════════════

/// Advance `pos` past the next comma, returning the field as string_view.
/// At end-of-line returns the remaining content.
static inline std::string_view next_field(std::string_view line, std::size_t& pos) {
    std::size_t start = pos;
    std::size_t comma = line.find(',', pos);
    if (comma == std::string_view::npos) {
        pos = line.size();
        return line.substr(start);
    }
    pos = comma + 1;
    return line.substr(start, comma - start);
}

bool CSVIngester::parse_line(std::string_view line, std::size_t row_num,
                             SalesRow& out, std::string& err_msg) const {
    // Expected: date, sku_id, region_code, tier, units_sold, price, channel
    std::size_t pos = 0;

    // 1) date
    auto f_date = next_field(line, pos);
    if (!validate_date(f_date)) {
        err_msg = "invalid date format (expected YYYY-MM-DD): \"";
        err_msg += std::string(f_date) + "\"";
        return false;
    }
    sv_to_buf(f_date, out.date, sizeof(out.date));

    // 2) sku_id
    auto f_sku = next_field(line, pos);
    if (f_sku.empty()) {
        err_msg = "sku_id is empty";
        return false;
    }
    sv_to_buf(f_sku, out.sku_id, sizeof(out.sku_id));

    // 3) region_code
    auto f_region = next_field(line, pos);
    if (f_region.empty()) {
        err_msg = "region_code is empty";
        return false;
    }
    sv_to_buf(f_region, out.region_code, sizeof(out.region_code));

    // 4) tier
    auto f_tier = next_field(line, pos);
    if (!parse_tier(f_tier, out.tier)) {
        err_msg = "invalid tier (expected 1/2/3/rural): \"";
        err_msg += std::string(f_tier) + "\"";
        return false;
    }

    // 5) units_sold (non-negative)
    auto f_units = next_field(line, pos);
    if (!parse_nonneg_double(f_units, out.units_sold)) {
        err_msg = "units_sold must be a non-negative number: \"";
        err_msg += std::string(f_units) + "\"";
        return false;
    }

    // 6) price
    auto f_price = next_field(line, pos);
    if (!parse_double(f_price, out.price)) {
        err_msg = "price is not a valid number: \"";
        err_msg += std::string(f_price) + "\"";
        return false;
    }

    // 7) channel
    auto f_channel = line.substr(pos);
    // Trim trailing \r if present (Windows line endings in mapped data)
    if (!f_channel.empty() && f_channel.back() == '\r') {
        f_channel.remove_suffix(1);
    }
    if (f_channel.empty()) {
        err_msg = "channel is empty";
        return false;
    }
    sv_to_buf(f_channel, out.channel, sizeof(out.channel));

    return true;
}

// ═════════════════════════════════════════════════════════════════════════════
// Public Ingestion Entry Point
// ═════════════════════════════════════════════════════════════════════════════

IngestResult CSVIngester::ingest(const std::string& csv_path,
                                 const std::string& error_log_path) const {
    IngestResult result{};
    auto t0 = std::chrono::steady_clock::now();

    // ── Memory-map the file ──────────────────────────────────────────────────
    MappedFile mf;
    if (!mf.open(csv_path)) {
        result.errors.push_back({0, "Failed to memory-map file: " + csv_path});
        return result;
    }

    const char* data = mf.data();
    const std::size_t file_size = mf.size();

    // ── Estimate row count for pre-allocation ────────────────────────────────
    // Heuristic: average row ≈ 60 bytes.  Over-allocating is cheap.
    const std::size_t estimated_rows = file_size / 50;
    result.rows.reserve(estimated_rows);

    // ── Scan lines ───────────────────────────────────────────────────────────
    std::size_t line_start = 0;
    std::size_t row_num    = 0;  // 0 = header

    while (line_start < file_size) {
        // Find end of current line
        const char* lf = static_cast<const char*>(
            std::memchr(data + line_start, '\n', file_size - line_start)
        );
        std::size_t line_end = lf ? static_cast<std::size_t>(lf - data)
                                  : file_size;

        std::size_t line_len = line_end - line_start;

        // Build a string_view for this line (strip trailing \r)
        std::string_view line(data + line_start, line_len);
        if (!line.empty() && line.back() == '\r') {
            line.remove_suffix(1);
        }

        ++row_num;

        if (row_num == 1) {
            // Skip header row
            line_start = line_end + 1;
            continue;
        }

        // Skip blank lines
        if (line.empty()) {
            line_start = line_end + 1;
            continue;
        }

        // Parse the row
        SalesRow row{};
        std::string err_msg;

        if (parse_line(line, row_num, row, err_msg)) {
            result.rows.push_back(row);
        } else {
            result.errors.push_back({row_num, std::move(err_msg)});
        }

        line_start = line_end + 1;
    }

    result.total_lines = row_num;

    // ── Throughput stats ─────────────────────────────────────────────────────
    auto t1 = std::chrono::steady_clock::now();
    result.elapsed_seconds = std::chrono::duration<double>(t1 - t0).count();
    result.rows_per_second = (result.elapsed_seconds > 0.0)
        ? static_cast<double>(result.rows.size()) / result.elapsed_seconds
        : 0.0;

    // ── Write error log ──────────────────────────────────────────────────────
    if (!error_log_path.empty() && !result.errors.empty()) {
        std::ofstream log(error_log_path, std::ios::trunc);
        if (log.is_open()) {
            log << "# CSV Ingestion Error Log\n"
                << "# Source: " << csv_path << "\n"
                << "# Total rows attempted: " << (result.total_lines - 1) << "\n"
                << "# Valid rows: " << result.rows.size() << "\n"
                << "# Errors: " << result.errors.size() << "\n"
                << "# Throughput: " << static_cast<int>(result.rows_per_second)
                << " rows/sec\n\n";

            for (const auto& e : result.errors) {
                log << "Row " << e.row << ": " << e.message << "\n";
            }
        }
    }

    std::cout << "[CSVIngester] " << csv_path << "\n"
              << "  ✓ " << result.rows.size() << " valid rows  |  "
              << result.errors.size() << " errors  |  "
              << static_cast<int>(result.rows_per_second) << " rows/sec  |  "
              << result.elapsed_seconds * 1000.0 << " ms\n";

    return result;
}

} // namespace fmcg
