#ifndef NSCAD_BENCH_REPORT_HPP
#define NSCAD_BENCH_REPORT_HPP

#include <cstddef>
#include <cstdint>

namespace nscad::bench {

enum class ReportFormat { Csv, Jsonl };

struct Number {
    bool present = false;
    std::uint64_t value = 0;
};

struct Ratio {
    bool present = false;
    double value = 0.0;
};

// One scenario row. Absent numbers are an empty CSV field and JSON null.
// result_checksum is a decimal digit string in JSONL, never a JSON number.
struct Row {
    const char* scenario = "";
    std::size_t n = 0;
    Number median_ns;
    Number min_ns;
    Number max_ns;
    Number allocs;
    Number peak_live_bytes;
    std::uint64_t result_size = 0;
    std::uint64_t result_checksum = 0;
    Number alloc_bytes;
    Number mean_ns;
    Number p95_ns;
    Number mad_ns;
    Ratio cv;
};

void write_header(ReportFormat format, bool alloc_counter, const char* mode);
void write_row(ReportFormat format, const Row& row);

} // namespace nscad::bench

#endif
