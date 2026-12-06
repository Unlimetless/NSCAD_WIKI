#include "bench_report.hpp"

#include <cstdio>
#include <iostream>

namespace nscad::bench {
namespace {

void csv_number(const Number& field) {
    if (field.present) {
        std::cout << field.value;
    }
}

void json_number(const char* key, const Number& field, bool comma) {
    std::cout << '"' << key << '"' << ':';
    if (field.present) {
        std::cout << field.value;
    } else {
        std::cout << "null";
    }
    if (comma) {
        std::cout << ',';
    }
}

} // namespace

void write_header(ReportFormat format, bool alloc_counter, const char* mode) {
    if (format != ReportFormat::Jsonl) {
        return;
    }
    const unsigned bits = static_cast<unsigned>(sizeof(void*) * 8u);
    std::cout << "{\"schema\":\"nscad-bench-run/1\",\"alloc_counter\":"
              << (alloc_counter ? "true" : "false")
              << ",\"pointer_bits\":" << bits
              << ",\"mode\":\"" << mode << "\"}\n";
}

void write_row(ReportFormat format, const Row& row) {
    if (format == ReportFormat::Csv) {
        std::cout << row.scenario << ',' << row.n << ',';
        csv_number(row.median_ns);
        std::cout << ',';
        csv_number(row.min_ns);
        std::cout << ',';
        csv_number(row.max_ns);
        std::cout << ',';
        csv_number(row.allocs);
        std::cout << ',';
        csv_number(row.peak_live_bytes);
        std::cout << ',' << row.result_size << ',' << row.result_checksum << ',';
        csv_number(row.alloc_bytes);
        std::cout << ',';
        csv_number(row.mean_ns);
        std::cout << ',';
        csv_number(row.p95_ns);
        std::cout << ',';
        csv_number(row.mad_ns);
        std::cout << ',';
        if (row.cv.present) {
            char buf[64];
            std::snprintf(buf, sizeof(buf), "%.17g", row.cv.value);
            std::cout << buf;
        }
        std::cout << '\n';
        return;
    }

    std::cout << "{\"scenario\":\"" << row.scenario << "\",\"n\":" << row.n << ',';
    json_number("median_ns", row.median_ns, true);
    json_number("min_ns", row.min_ns, true);
    json_number("max_ns", row.max_ns, true);
    json_number("allocs", row.allocs, true);
    json_number("peak_live_bytes", row.peak_live_bytes, true);
    std::cout << "\"result_size\":" << row.result_size
              << ",\"result_checksum\":\"" << row.result_checksum << "\",";
    json_number("alloc_bytes", row.alloc_bytes, true);
    json_number("mean_ns", row.mean_ns, true);
    json_number("p95_ns", row.p95_ns, true);
    json_number("mad_ns", row.mad_ns, true);
    std::cout << "\"cv\":";
    if (row.cv.present) {
        char buf[64];
        std::snprintf(buf, sizeof(buf), "%.17g", row.cv.value);
        std::cout << buf;
    } else {
        std::cout << "null";
    }
    std::cout << "}\n";
}

} // namespace nscad::bench
