#pragma once

/**
 * @file  csv_ingester.h
 * @brief High-performance, memory-mapped CSV ingester for SKU sales data.
 *
 * Performance characteristics:
 *   • Memory-maps the file (mmap on Linux, CreateFileMapping on Windows)
 *     to avoid read() syscall overhead on files >1 GB.
 *   • Zero-copy field extraction via std::string_view into the mapped region.
 *   • Hand-rolled numeric parsers (no strtod / istringstream) — avoids
 *     locale overhead and unnecessary allocations.
 *   • Pre-allocates the output vector based on estimated row count.
 *   • Target throughput: >500 K rows/sec on commodity hardware.
 *
 * Expected CSV columns (header row is mandatory):
 *   date, sku_id, region_code, tier, units_sold, price, channel
 *
 * Validation rules:
 *   • date   — must match YYYY-MM-DD with valid month/day ranges
 *   • units_sold — must be non-negative
 *   • tier   — must be one of: "1", "2", "3", "rural"
 *   • All seven columns must be present on every row
 *
 * Parse errors are collected with row numbers and written to a log file.
 */

#include <string>
#include <string_view>
#include <vector>
#include <cstddef>
#include <cstdint>

namespace fmcg {

// ═════════════════════════════════════════════════════════════════════════════
// Data Structures
// ═════════════════════════════════════════════════════════════════════════════

/**
 * @brief Tier classification for retail distribution.
 */
enum class Tier : uint8_t {
    T1    = 1,
    T2    = 2,
    T3    = 3,
    Rural = 4,
};

/// Convert a Tier enum to its string representation.
const char* tier_to_string(Tier t);

/// Parse a string_view into a Tier.  Returns false if invalid.
bool parse_tier(std::string_view sv, Tier& out);

/**
 * @brief A single validated SKU-level sales record.
 *
 * This struct matches the CSV schema:
 *   date, sku_id, region_code, tier, units_sold, price, channel
 */
struct SalesRow {
    char     date[11];        // "YYYY-MM-DD\0" — fixed buffer, no heap alloc
    char     sku_id[32];
    char     region_code[16];
    Tier     tier;
    double   units_sold;
    double   price;
    char     channel[16];
};

/**
 * @brief Describes a single parse error with its row number and message.
 */
struct ParseError {
    std::size_t  row;         // 1-indexed (header = row 1)
    std::string  message;
};

/**
 * @brief Result returned by CSVIngester::ingest().
 */
struct IngestResult {
    std::vector<SalesRow>   rows;
    std::vector<ParseError> errors;
    std::size_t             total_lines;     // including header
    double                  elapsed_seconds;
    double                  rows_per_second;
};

// ═════════════════════════════════════════════════════════════════════════════
// Memory-Mapped File (RAII wrapper)
// ═════════════════════════════════════════════════════════════════════════════

/**
 * @brief Cross-platform RAII memory-mapped file.
 *        Uses mmap() on Linux/macOS, CreateFileMapping on Windows.
 */
class MappedFile {
public:
    MappedFile() = default;
    ~MappedFile();

    MappedFile(const MappedFile&) = delete;
    MappedFile& operator=(const MappedFile&) = delete;
    MappedFile(MappedFile&& o) noexcept;
    MappedFile& operator=(MappedFile&& o) noexcept;

    /// Map the file at `path`.  Returns false on failure.
    bool open(const std::string& path);

    /// Release the mapping.
    void close();

    const char* data()  const { return data_; }
    std::size_t size()  const { return size_; }
    bool        valid() const { return data_ != nullptr; }

private:
    const char* data_ = nullptr;
    std::size_t size_ = 0;

#ifdef _WIN32
    void* file_handle_    = nullptr;   // HANDLE
    void* mapping_handle_ = nullptr;   // HANDLE
#else
    int fd_ = -1;
#endif
};

// ═════════════════════════════════════════════════════════════════════════════
// CSV Ingester
// ═════════════════════════════════════════════════════════════════════════════

/**
 * @brief High-throughput, memory-mapped CSV parser for SKU sales data.
 */
class CSVIngester {
public:
    /**
     * @brief Ingest a CSV file and return validated SalesRow records.
     *
     * @param csv_path       Path to the CSV file.
     * @param error_log_path Optional path to write parse errors.
     *                       Pass "" to skip error logging to disk.
     * @return IngestResult   Contains valid rows, errors, and throughput stats.
     */
    IngestResult ingest(const std::string& csv_path,
                        const std::string& error_log_path = "") const;

    // ── Static Validation Helpers (public for unit testing) ──────────────────

    /// Validate a date string is exactly "YYYY-MM-DD" with valid ranges.
    static bool validate_date(std::string_view sv);

    /// Fast double parser — no locale, no exceptions.
    /// Returns false if the string is not a valid number.
    static bool parse_double(std::string_view sv, double& out);

    /// Fast non-negative integer parser.
    static bool parse_nonneg_double(std::string_view sv, double& out);

private:
    /// Parse a single CSV line into a SalesRow.
    /// Returns true on success; on failure, `err_msg` is populated.
    bool parse_line(std::string_view line, std::size_t row_num,
                    SalesRow& out, std::string& err_msg) const;

    /// Copy a string_view into a fixed-size char buffer, null-terminated.
    static void sv_to_buf(std::string_view sv, char* buf, std::size_t buf_size);
};

} // namespace fmcg
