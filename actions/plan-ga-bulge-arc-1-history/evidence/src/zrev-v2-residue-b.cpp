// Independent Phase 3 Round 2 reviewer probe, unit ga-bulge-arc batch 1.
// Part A: re-runs the seven declared Residue grep patterns of plan-v2.md against plan-v2.md.
// Part B: post-fix coverage drives of the patched Geometry entry points.
// Linked against the Q5-applied kernel (run_probe.py --plan plan-v2.md).
// No changed kernel function body is copied or reimplemented in this file.
#include "nscad/geometry.hpp"
#include <cmath>
#include <cstdio>
#include <fstream>
#include <limits>
#include <string>
#include <vector>

using namespace nscad::kernel;

namespace {

// Minimal unanchored matcher for the declared extended-regex patterns:
// literals, '.', '\\' escapes and '[...]' classes (no quantifiers are used).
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
                if (ti < txt.size() && txt[ti] == pat[j]) { hit = true; }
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

const char* tf(bool b) { return b ? "true" : "false"; }

void drive(const char* tag, const Point2D& p1, const Point2D& p2, double bulge) {
    const Point2D m = Geometry::bulge_midpoint(p1, p2, bulge);
    const double v = Geometry::bulge_segment_length(p1, p2, bulge);
    const BulgeKind k = Geometry::bulge_kind(p1, p2, bulge);
    std::printf("case=%s kind=%s is_arc=%s mid_x=%.17g mid_y=%.17g mid_isnan=%s len=%.17g len_isnan=%s len_isinf=%s\n",
                tag,
                k == BulgeKind::Straight ? "Straight" : (k == BulgeKind::Arc ? "Arc" : "Degenerate"),
                tf(Geometry::is_arc_bulge(p1, p2, bulge)),
                m.x, m.y, tf(std::isnan(m.x) && std::isnan(m.y)),
                v, tf(std::isnan(v)), tf(std::isinf(v)));
}

} // namespace

int main() {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double inf = std::numeric_limits<double>::infinity();
    const double dmax = std::numeric_limits<double>::max();
    const Point2D o{0.0, 0.0};
    const Point2D e{2.0, 0.0};

    // ---- Part B: post-fix coverage of the changed functions ----
    drive("finite_straight", o, e, 0.0);
    drive("finite_semicircle", o, e, 1.0);
    drive("short_chord_degenerate", o, Point2D{1e-6, 0.0}, 3.0);
    drive("envelope_semicircle", Point2D{-1e8, 0.0}, Point2D{1e8, 0.0}, 1.0);
    drive("nan_bulge", o, e, nan);
    drive("pos_inf_bulge", o, e, inf);
    drive("neg_inf_bulge", o, e, -inf);
    drive("nan_coord", Point2D{nan, 0.0}, e, 1.0);
    drive("inf_coord", Point2D{inf, 0.0}, e, 1.0);
    drive("overflow_chord", Point2D{1.0e308, 0.0}, Point2D{-1.0e308, 0.0}, 1.0);
    drive("arc_overflow", o, e, 1e300);
    drive("dbl_max_bulge", o, e, dmax);
    drive("dbl_max_endpoint", o, Point2D{dmax, 0.0}, 1.0);
    drive("sum_overflow_straight", Point2D{1.5e308, 0.0}, Point2D{1.5e308, 0.0}, 0.0);
    drive("sum_overflow_short_chord", Point2D{1.5e308, 0.0}, Point2D{1.5e308, 5e-7}, 5.0);
    drive("sagitta_below_eps", o, e, 5e-7);
    drive("sagitta_above_eps", o, e, 2e-6);

    // ---- Part A: declared Residue grep patterns of plan-v2.md ----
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
