// Independent Phase 3 Round 2 reviewer probe, unit ga-bulge-arc batch 1.
// Re-runs the seven declared Residue grep patterns of plan-v2.md against plan-v2.md
// and links against the Q5-applied kernel (run_probe.py --plan plan-v2.md).
// No changed kernel function body is copied or reimplemented here.
#include "nscad/geometry.hpp"
#include <cstdio>
#include <fstream>
#include <string>
#include <vector>

using namespace nscad::kernel;

namespace {

// Minimal unanchored matcher for the declared extended-regex patterns:
// literals, '.', '\\' escapes and '[...]' classes (no quantifiers used).
bool match_here(const std::string& pat, std::size_t pi, const std::string& txt, std::size_t ti) {
    while (pi < pat.size()) {
        const char c = pat[pi];
        if (c == '\\' && pi + 1 < pat.size()) {
            if (ti >= txt.size() || txt[ti] != pat[pi + 1]) { return false; }
            pi += 2; ++ti; continue;
        }
        if (c == '[') {
            std::size_t j = pi + 1;
            bool neg = false;
            if (j < pat.size() && pat[j] == '^') { neg = true; ++j; }
            bool hit = false;
            while (j < pat.size() && pat[j] != ']') {
                if (txt.size() > ti && txt[ti] == pat[j]) { hit = true; }
                ++j;
            }
            if (ti >= txt.size() || hit == neg) { return false; }
            pi = (j < pat.size()) ? j + 1 : j; ++ti; continue;
        }
        if (c == '.') {
            if (ti >= txt.size() || txt[ti] == '\n') { return false; }
            ++pi; ++ti; continue;
        }
        if (ti >= txt.size() || txt[ti] != c) { return false; }
        ++pi; ++ti;
    }
    return true;
}

bool contains(const std::string& pat, const std::string& txt) {
    for (std::size_t i = 0; i <= txt.size(); ++i) {
        if (match_here(pat, 0, txt, i)) { return true; }
    }
    return false;
}

} // namespace

int main() {
    // ---- Q5-tree kernel calls (patched Geometry entry points) ----
    const Point2D a{0.0, 0.0};
    const Point2D b{2.0, 0.0};
    const Point2D m = Geometry::bulge_midpoint(a, b, 0.0);
    const double v = Geometry::bulge_segment_length(a, b, 0.0);
    std::printf("kernel straight_mid x=%.17g y=%.17g\n", m.x, m.y);
    std::printf("kernel straight_len v=%.17g\n", v);
    std::printf("kernel straight is_arc=%d kind_arc=%d\n",
                Geometry::is_arc_bulge(a, b, 0.0) ? 1 : 0,
                Geometry::bulge_kind(a, b, 0.0) == BulgeKind::Arc ? 1 : 0);

    // ---- declared Residue grep patterns of plan-v2.md ----
    const char* path = "/tmp/nscad-plan/ga-bulge-arc-1/plan-v2.md";
    std::ifstream in(path);
    if (!in) { std::printf("plan_open=failed\n"); return 1; }
    std::vector<std::string> lines;
    std::string ln;
    while (std::getline(in, ln)) { lines.push_back(ln); }
    std::printf("plan_lines=%zu\n", lines.size());

    const char* pats[7] = {
        "gba_b1_q[5]-",
        "gba_b1_oracl[e]-2",
        "plan-v[1]\\.md",
        "gba_b1_re[d]\\.result\\.txt:1[1]",
        "midpoint when the finite segment is Straight or short-chord Degenerate[.]",
        "keep the finite chord midpoint on Straight and short-chord Degenerate[.]",
        "and the chord length[.]"
    };
    for (int p = 0; p < 7; ++p) {
        int hits = 0;
        for (std::size_t i = 0; i < lines.size(); ++i) {
            if (contains(pats[p], lines[i])) {
                ++hits;
                std::printf("cmd%d hit plan-v2.md:%zu text=%s\n", p + 1, i + 1, lines[i].c_str());
            }
        }
        std::printf("cmd%d pattern=%s hits=%d\n", p + 1, pats[p], hits);
    }
    return 0;
}
