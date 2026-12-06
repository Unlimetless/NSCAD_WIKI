#include "bench_alloc.hpp"
#include "bench_report.hpp"
#include "bench_scenarios.hpp"

#include <chrono>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <string>
#include <string_view>
#include <vector>

namespace {

struct Sample {
    std::uint64_t ns = 0;
    std::uint64_t allocs = 0;
    std::uint64_t alloc_bytes = 0;
    std::uint64_t peak = 0;
    nscad::bench::BenchResult result;
};

using ScenarioFn = nscad::bench::BenchResult (*)(std::size_t);

Sample measure_once(ScenarioFn fn, std::size_t n) {
    nscad::bench::alloc_reset();
    nscad::bench::alloc_arm(true);
    const auto t0 = std::chrono::steady_clock::now();
    nscad::bench::BenchResult result = fn(n);
    const auto t1 = std::chrono::steady_clock::now();
    nscad::bench::alloc_arm(false);
    const nscad::bench::AllocTally tally = nscad::bench::alloc_tally();
    Sample sample;
    sample.ns = static_cast<std::uint64_t>(
        std::chrono::duration_cast<std::chrono::nanoseconds>(t1 - t0).count());
    sample.allocs = tally.allocs;
    sample.alloc_bytes = tally.alloc_bytes;
    sample.peak = tally.peak_live_bytes;
    sample.result = result;
    return sample;
}

struct Scenario {
    std::string_view name;
    ScenarioFn fn;
};

constexpr int kWarmup = 1;
constexpr int kRuns = 5;

void sort_values(std::uint64_t* values, int count) {
    for (int i = 1; i < count; ++i) {
        const std::uint64_t key = values[i];
        int j = i;
        while (j > 0 && values[j - 1] > key) {
            values[j] = values[j - 1];
            j -= 1;
        }
        values[j] = key;
    }
}

std::uint64_t mean_ns(const Sample* runs) {
    std::uint64_t sum = 0;
    for (int i = 0; i < kRuns; ++i) {
        sum += runs[i].ns;
    }
    return (sum + static_cast<std::uint64_t>(kRuns / 2)) / static_cast<std::uint64_t>(kRuns);
}

std::uint64_t mad_ns(const Sample* runs, std::uint64_t median) {
    std::uint64_t dev[kRuns];
    for (int i = 0; i < kRuns; ++i) {
        dev[i] = runs[i].ns > median ? runs[i].ns - median : median - runs[i].ns;
    }
    sort_values(dev, kRuns);
    return dev[kRuns / 2];
}

bool cv_of(const Sample* runs, double* out) {
    std::uint64_t sum = 0;
    for (int i = 0; i < kRuns; ++i) {
        sum += runs[i].ns;
    }
    if (sum == 0) {
        return false;
    }
    const double mean = static_cast<double>(sum) / static_cast<double>(kRuns);
    double acc = 0.0;
    for (int i = 0; i < kRuns; ++i) {
        const double delta = static_cast<double>(runs[i].ns) - mean;
        acc += delta * delta;
    }
    *out = std::sqrt(acc / static_cast<double>(kRuns)) / mean;
    return true;
}

int run_scenario(const Scenario& scenario, std::size_t n, nscad::bench::ReportFormat format) {
    for (int i = 0; i < kWarmup; ++i) {
        const Sample warm = measure_once(scenario.fn, n);
        if (!warm.result.ok) {
            std::cerr << scenario.name << " n=" << n << " warmup failed\n";
            return 1;
        }
    }
    Sample runs[kRuns];
    for (int i = 0; i < kRuns; ++i) {
        runs[i] = measure_once(scenario.fn, n);
        if (!runs[i].result.ok) {
            std::cerr << scenario.name << " n=" << n << " run failed\n";
            return 1;
        }
        if (runs[i].result.result_size != runs[0].result.result_size ||
            runs[i].result.result_checksum != runs[0].result.result_checksum) {
            std::cerr << scenario.name << " n=" << n << " checksum mismatch\n";
            return 1;
        }
    }
    int order[kRuns];
    for (int i = 0; i < kRuns; ++i) {
        order[i] = i;
    }
    for (int i = 0; i < kRuns; ++i) {
        for (int j = i + 1; j < kRuns; ++j) {
            if (runs[order[j]].ns < runs[order[i]].ns) {
                const int tmp = order[i];
                order[i] = order[j];
                order[j] = tmp;
            }
        }
    }
    const Sample& med = runs[order[kRuns / 2]];
    std::uint64_t min_ns = runs[0].ns;
    std::uint64_t max_ns = runs[0].ns;
    for (int i = 1; i < kRuns; ++i) {
        if (runs[i].ns < min_ns) {
            min_ns = runs[i].ns;
        }
        if (runs[i].ns > max_ns) {
            max_ns = runs[i].ns;
        }
    }

    nscad::bench::Row row;
    row.scenario = scenario.name.data();
    row.n = n;
    row.result_size = med.result.result_size;
    row.result_checksum = med.result.result_checksum;
    if (nscad::bench::alloc_counting()) {
        row.allocs.present = true;
        row.allocs.value = med.allocs;
        row.alloc_bytes.present = true;
        row.alloc_bytes.value = med.alloc_bytes;
        row.peak_live_bytes.present = true;
        row.peak_live_bytes.value = med.peak;
    } else {
        row.median_ns.present = true;
        row.median_ns.value = med.ns;
        row.min_ns.present = true;
        row.min_ns.value = min_ns;
        row.max_ns.present = true;
        row.max_ns.value = max_ns;
        row.mean_ns.present = true;
        row.mean_ns.value = mean_ns(runs);
        row.mad_ns.present = true;
        row.mad_ns.value = mad_ns(runs, med.ns);
        if constexpr (kRuns >= 20) {
            const int rank = (95 * kRuns + 99) / 100;
            std::uint64_t times[kRuns];
            for (int i = 0; i < kRuns; ++i) {
                times[i] = runs[i].ns;
            }
            sort_values(times, kRuns);
            row.p95_ns.present = true;
            row.p95_ns.value = times[rank - 1];
        }
        double cv = 0.0;
        if (cv_of(runs, &cv)) {
            row.cv.present = true;
            row.cv.value = cv;
        }
    }
    nscad::bench::write_row(format, row);
    return 0;
}

void usage() {
    std::cerr << "usage: kernel_bench --smoke | --full [--scenario NAME] [--format csv|jsonl]\n";
}

} // namespace

int main(int argc, char** argv) {
    bool smoke = false;
    bool full = false;
    nscad::bench::ReportFormat format = nscad::bench::ReportFormat::Csv;
    std::vector<std::string> only;
    for (int i = 1; i < argc; ++i) {
        const std::string_view arg(argv[i]);
        if (arg == "--smoke") {
            smoke = true;
        } else if (arg == "--full") {
            full = true;
        } else if (arg == "--scenario") {
            if (i + 1 >= argc) {
                usage();
                return 2;
            }
            only.emplace_back(argv[++i]);
        } else if (arg == "--format") {
            if (i + 1 >= argc) {
                usage();
                return 2;
            }
            const std::string_view kind(argv[++i]);
            if (kind == "csv") {
                format = nscad::bench::ReportFormat::Csv;
            } else if (kind == "jsonl") {
                format = nscad::bench::ReportFormat::Jsonl;
            } else {
                usage();
                return 2;
            }
        } else {
            usage();
            return 2;
        }
    }
    if (smoke == full) {
        usage();
        return 2;
    }

    const Scenario all[] = {
        {"boolean_comb", nscad::bench::boolean_comb},
        {"offset_comb", nscad::bench::offset_comb},
        {"round_trip", nscad::bench::round_trip},
        {"simplify_ring", nscad::bench::simplify_ring},
    };

    for (const auto& name : only) {
        bool found = false;
        for (const auto& scenario : all) {
            if (scenario.name == name) {
                found = true;
            }
        }
        if (!found) {
            std::cerr << "unknown scenario " << name << '\n';
            return 2;
        }
    }

    nscad::bench::write_header(format, nscad::bench::alloc_counting(), smoke ? "smoke" : "full");

    for (const auto& scenario : all) {
        if (!only.empty()) {
            bool wanted = false;
            for (const auto& name : only) {
                if (name == scenario.name) {
                    wanted = true;
                }
            }
            if (!wanted) {
                continue;
            }
        }
        const bool simplify = scenario.name == "simplify_ring";
        if (smoke) {
            const std::size_t n = (scenario.name == "round_trip") ? 4 : (simplify ? 8 : 2);
            if (run_scenario(scenario, n, format) != 0) {
                return 1;
            }
        } else {
            const std::size_t cap = (scenario.name == "round_trip") ? 64 : (simplify ? 16384 : 32);
            for (std::size_t n = 1; n <= cap; n *= 2) {
                if (run_scenario(scenario, n, format) != 0) {
                    return 1;
                }
            }
        }
    }
    return 0;
}
