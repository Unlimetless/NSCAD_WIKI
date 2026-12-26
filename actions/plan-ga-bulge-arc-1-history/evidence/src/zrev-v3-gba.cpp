// Independent Phase 3 Round 3 reviewer post-fix probe, unit ga-bulge-arc batch 1.
// Linked against the Q5-applied kernel (run_probe.py --plan plan-v3.md).
// Every printed value comes from the real patched Geometry entry points.
// No changed function body is copied or reimplemented in this file.
#include "nscad/database.hpp"
#include "nscad/entities.hpp"
#include "nscad/geometry.hpp"
#include "nscad/grip.hpp"
#include "nscad/snap_engine.hpp"

#include <bit>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <limits>
#include <span>
#include <string>
#include <vector>

using namespace nscad::kernel;

namespace {

const double kQNaN = std::numeric_limits<double>::quiet_NaN();
const double kPInf = std::numeric_limits<double>::infinity();
const double kNInf = -std::numeric_limits<double>::infinity();
const double kDMax = std::numeric_limits<double>::max();

bool bits_eq(double a, double b) noexcept {
    return std::bit_cast<std::uint64_t>(a) == std::bit_cast<std::uint64_t>(b);
}

const char* kind_name(BulgeKind k) noexcept {
    if (k == BulgeKind::Straight) { return "Straight"; }
    if (k == BulgeKind::Arc) { return "Arc"; }
    return "Degenerate";
}

void print_drive(const char* tag, const Point2D& p1, const Point2D& p2, double bulge) {
    const BulgeKind k = Geometry::bulge_kind(p1, p2, bulge);
    const bool is_arc = Geometry::is_arc_bulge(p1, p2, bulge);
    BulgeArc arc;
    const bool hit = Geometry::bulge_arc(p1, p2, bulge, arc);
    const Point2D mid = Geometry::bulge_midpoint(p1, p2, bulge);
    const double len = Geometry::bulge_segment_length(p1, p2, bulge);
    std::printf(
        "drive=%s kind=%s is_arc=%d arc_hit=%d mid_x=%.17g mid_y=%.17g mid_nan=%d "
        "len=%.17g len_nan=%d len_inf=%d mid_x_bits=%016llx mid_y_bits=%016llx len_bits=%016llx\n",
        tag, kind_name(k), is_arc ? 1 : 0, hit ? 1 : 0, mid.x, mid.y,
        (std::isnan(mid.x) && std::isnan(mid.y)) ? 1 : 0, len, std::isnan(len) ? 1 : 0,
        std::isinf(len) ? 1 : 0,
        static_cast<unsigned long long>(std::bit_cast<std::uint64_t>(mid.x)),
        static_cast<unsigned long long>(std::bit_cast<std::uint64_t>(mid.y)),
        static_cast<unsigned long long>(std::bit_cast<std::uint64_t>(len)));
}

void print_pin_len(const char* tag, double measured, double expected, double tol) {
    const double abs_diff = std::fabs(measured - expected);
    std::printf("pin=%s measured=%.17g expected=%.17g tol=%.17g bits_eq=%d abs=%.17g within=%d\n",
                tag, measured, expected, tol, bits_eq(measured, expected) ? 1 : 0, abs_diff,
                bits_eq(tol, 0.0) ? (bits_eq(measured, expected) ? 1 : 0)
                                  : ((abs_diff <= tol) ? 1 : 0));
}

void print_pin_pt(const char* tag, const Point2D& measured, const Point2D& expected) {
    std::printf("pin=%s mx=%.17g my=%.17g ex=%.17g ey=%.17g bits_eq=%d\n", tag, measured.x,
                measured.y, expected.x, expected.y,
                (bits_eq(measured.x, expected.x) && bits_eq(measured.y, expected.y)) ? 1 : 0);
}

bool match_here(const std::string& pat, std::size_t pi, const std::string& txt, std::size_t ti) {
    while (pi < pat.size()) {
        const char c = pat[pi];
        if (c == '\\' && (pi + 1) < pat.size()) {
            if (ti >= txt.size() || txt[ti] != pat[pi + 1]) { return false; }
            pi += 2;
            ++ti;
            continue;
        }
        if (c == '[') {
            std::size_t j = pi + 1;
            bool hit = false;
            while (j < pat.size() && pat[j] != ']') {
                if (ti < txt.size() && txt[ti] == pat[j]) { hit = true; }
                ++j;
            }
            if (ti >= txt.size() || !hit) { return false; }
            pi = (j < pat.size()) ? (j + 1) : j;
            ++ti;
            continue;
        }
        if (c == '.') {
            if (ti >= txt.size() || txt[ti] == '\n') { return false; }
            ++pi;
            ++ti;
            continue;
        }
        if (ti >= txt.size() || txt[ti] != c) { return false; }
        ++pi;
        ++ti;
    }
    return true;
}

bool contains_pat(const std::string& pat, const std::string& txt) {
    for (std::size_t i = 0; i <= txt.size(); ++i) {
        if (match_here(pat, 0, txt, i)) { return true; }
    }
    return false;
}

void scan_residue(const char* path) {
    std::ifstream in(path);
    std::vector<std::string> lines;
    std::string line;
    while (std::getline(in, line)) { lines.push_back(line); }
    const char* pats[] = {
        "gba_b1_q[5]-",
        "gba_b1_oracl[e]-2",
        "plan-v[1]\\.md",
        "plan-v\\[1\\]\\.md",
        "plan-v[2]\\.md",
        "gba_b1_re[d]\\.result\\.txt:1[1]",
        "gba_b1_redv[2]\\.result\\.txt",
        "on the same invalid input[s]",
        "keep the finite chord length on Straight and short-chord Degenerate[.]",
        "midpoint when the finite segment is Straight or short-chord Degenerate[.]",
        "keep the finite chord midpoint on Straight and short-chord Degenerate[.]",
        "and the chord length[.]",
    };
    std::printf("residue_plan_lines=%zu\n", lines.size());
    for (std::size_t p = 0; p < (sizeof(pats) / sizeof(pats[0])); ++p) {
        int hits = 0;
        for (std::size_t i = 0; i < lines.size(); ++i) {
            if (contains_pat(pats[p], lines[i])) {
                ++hits;
                std::printf("residue_hit pat=%zu line=%zu text=%s\n", p + 1, i + 1,
                            lines[i].c_str());
            }
        }
        std::printf("residue_cmd=%zu hits=%d\n", p + 1, hits);
    }
}

CadEntity make_open_poly(double bulge) {
    CadEntity e;
    e.become(EntityType::Polyline);
    e.points() = {{0.0, 0.0}, {2.0, 0.0}};
    e.bulges() = {bulge, 0.0};
    return e;
}

}  // namespace

int main() {
    const Point2D origin{0.0, 0.0};
    const Point2D two{2.0, 0.0};
    const Point2D diag{2.0, 4.0};

    print_drive("noarc_b0", origin, two, 0.0);
    print_drive("noarc_b1e13", origin, two, 1e-13);
    print_drive("noarc_zero_chord", Point2D{1.0, 1.0}, Point2D{1.0, 1.0}, 1.0);
    print_drive("noarc_b1e300", origin, two, 1e300);
    print_drive("nan_bulge", origin, two, kQNaN);
    print_drive("pinf_bulge", origin, two, kPInf);
    print_drive("ninf_bulge", origin, two, kNInf);
    print_drive("nan_p1x", Point2D{kQNaN, 0.0}, two, 1.0);
    print_drive("nan_p1y", Point2D{0.0, kQNaN}, two, 1.0);
    print_drive("nan_p2x", origin, Point2D{kQNaN, 0.0}, 1.0);
    print_drive("nan_p2y", origin, Point2D{2.0, kQNaN}, 1.0);
    print_drive("inf_p1x", Point2D{kPInf, 0.0}, two, 1.0);
    print_drive("ninf_p2y", origin, Point2D{2.0, kNInf}, 1.0);
    print_drive("overflow_chord", Point2D{1.0e308, 0.0}, Point2D{-1.0e308, 0.0}, 1.0);
    print_drive("arc_ovf_1e300", origin, two, 1e300);
    print_drive("dbl_max_bulge", origin, two, kDMax);
    print_drive("dbl_max_endpoint", origin, Point2D{kDMax, 0.0}, 1.0);
    print_drive("straight0", origin, two, 0.0);
    print_drive("diag_1e13", origin, diag, 1e-13);
    print_drive("short_deg_1e6", origin, Point2D{1e-6, 0.0}, 3.0);
    print_drive("semicircle", origin, two, 1.0);
    print_drive("envelope_1e8", Point2D{-1e8, 0.0}, Point2D{1e8, 0.0}, 1.0);
    print_drive("sum_ovf_straight", Point2D{1.5e308, 0.0}, Point2D{1.5e308, 0.0}, 0.0);
    print_drive("sum_ovf_deg", Point2D{1.5e308, 0.0}, Point2D{1.5e308, 5e-7}, 5.0);
    print_drive("kind_1e6", origin, two, 1e-6);
    print_drive("kind_neg1", origin, two, -1.0);
    print_drive("kind_2e6", origin, two, 2e-6);
    print_drive("arc_05", origin, two, 0.5);
    print_drive("straddle_below_5e7", origin, two, 5e-7);
    print_drive("straddle_at_1e6", origin, two, 1e-6);
    print_drive("straddle_above_2e6", origin, two, 2e-6);
    print_drive("straddle_above_1e4", origin, two, 1e-4);
    print_drive("frozen_05", Point2D{41234567.0, 4567890.0}, Point2D{41234587.0, 4567890.0},
                0.5);

    BulgeArc noarc;
    noarc.radius = 7.0;
    const bool c0 = Geometry::bulge_arc(origin, two, 0.0, noarc);
    const bool c1 = Geometry::bulge_arc(origin, two, 1e-13, noarc);
    const bool c2 = Geometry::bulge_arc(Point2D{1.0, 1.0}, Point2D{1.0, 1.0}, 1.0, noarc);
    const bool c3 = Geometry::bulge_arc(origin, two, 1e300, noarc);
    const bool c4 = Geometry::bulge_arc(origin, two, kQNaN, noarc);
    std::printf("noarc_calls b0=%d b1=%d b2=%d b3=%d b4=%d radius=%.17g\n", c0 ? 1 : 0,
                c1 ? 1 : 0, c2 ? 1 : 0, c3 ? 1 : 0, c4 ? 1 : 0, noarc.radius);
    print_pin_len("noarc_radius", noarc.radius, 7.0, 0.0);
    print_pin_len("noarc_area", Geometry::bulge_segment_area(origin, two, 0.0), 0.0, 0.0);
    print_pin_pt("noarc_diag_mid", Geometry::bulge_midpoint(origin, diag, 1e-13),
                 Point2D{1.0, 2.0});

    print_pin_pt("straight_mid", Geometry::bulge_midpoint(origin, two, 0.0), Point2D{1.0, 0.0});
    print_pin_len("straight_len", Geometry::bulge_segment_length(origin, two, 0.0), 2.0, 0.0);
    print_pin_pt("short_mid", Geometry::bulge_midpoint(origin, Point2D{1e-6, 0.0}, 3.0),
                 Point2D{5e-7, 0.0});
    print_pin_len("short_len", Geometry::bulge_segment_length(origin, Point2D{1e-6, 0.0}, 3.0),
                  1e-6, 0.0);
    print_pin_pt("semi_mid", Geometry::bulge_midpoint(origin, two, 1.0), Point2D{1.0, -1.0});
    print_pin_len("semi_len", Geometry::bulge_segment_length(origin, two, 1.0), PI, 1e-15);
    print_pin_pt("env_mid", Geometry::bulge_midpoint(Point2D{-1e8, 0.0}, Point2D{1e8, 0.0}, 1.0),
                 Point2D{0.0, -1e8});
    print_pin_len("env_len",
                  Geometry::bulge_segment_length(Point2D{-1e8, 0.0}, Point2D{1e8, 0.0}, 1.0),
                  PI * 1e8, 1e-6);
    print_pin_len("sum_straight_len",
                  Geometry::bulge_segment_length(Point2D{1.5e308, 0.0}, Point2D{1.5e308, 0.0},
                                                 0.0),
                  0.0, 0.0);
    print_pin_len("sum_deg_len",
                  Geometry::bulge_segment_length(Point2D{1.5e308, 0.0}, Point2D{1.5e308, 5e-7},
                                                 5.0),
                  5e-7, 0.0);

    CadEntity nan_poly = make_open_poly(kQNaN);
    const std::vector<GripPoint> nan_grips = grip_points(nan_poly);
    std::printf("grip_nan n=%zu\n", nan_grips.size());
    if (nan_grips.size() >= 3) {
        std::printf("grip_nan_mid x=%.17g y=%.17g nan=%d\n", nan_grips[2].position.x,
                    nan_grips[2].position.y,
                    (std::isnan(nan_grips[2].position.x) && std::isnan(nan_grips[2].position.y))
                        ? 1
                        : 0);
    }
    CadEntity inf_poly = make_open_poly(kPInf);
    const std::vector<GripPoint> inf_grips = grip_points(inf_poly);
    std::printf("grip_inf n=%zu\n", inf_grips.size());
    if (inf_grips.size() >= 3) {
        std::printf("grip_inf_mid x=%.17g y=%.17g nan=%d\n", inf_grips[2].position.x,
                    inf_grips[2].position.y,
                    (std::isnan(inf_grips[2].position.x) && std::isnan(inf_grips[2].position.y))
                        ? 1
                        : 0);
    }
    CadEntity semi_poly = make_open_poly(1.0);
    const std::vector<GripPoint> semi_grips = grip_points(semi_poly);
    std::printf("grip_semi n=%zu\n", semi_grips.size());
    if (semi_grips.size() >= 3) {
        std::printf("grip_semi_mid x=%.17g y=%.17g\n", semi_grips[2].position.x,
                    semi_grips[2].position.y);
    }

    const SnapEngine engine(SNAP_MIDPOINT, 10.0);
    const CadEntity* nan_ptr = &nan_poly;
    const SnapResult nan_snap =
        engine.snap(Point2D{1.0, 0.0}, std::span<const CadEntity* const>(&nan_ptr, 1));
    std::printf("snap_nan snapped=%d mode=%d x=%.17g y=%.17g nan=%d\n",
                nan_snap.snapped ? 1 : 0, static_cast<int>(nan_snap.mode), nan_snap.point.x,
                nan_snap.point.y,
                (std::isnan(nan_snap.point.x) && std::isnan(nan_snap.point.y)) ? 1 : 0);
    const CadEntity* inf_ptr = &inf_poly;
    const SnapResult inf_snap =
        engine.snap(Point2D{1.0, 0.0}, std::span<const CadEntity* const>(&inf_ptr, 1));
    std::printf("snap_inf snapped=%d mode=%d x=%.17g y=%.17g nan=%d\n",
                inf_snap.snapped ? 1 : 0, static_cast<int>(inf_snap.mode), inf_snap.point.x,
                inf_snap.point.y,
                (std::isnan(inf_snap.point.x) && std::isnan(inf_snap.point.y)) ? 1 : 0);
    const CadEntity* semi_ptr = &semi_poly;
    const SnapResult semi_snap =
        engine.snap(Point2D{1.0, -1.0}, std::span<const CadEntity* const>(&semi_ptr, 1));
    std::printf("snap_semi snapped=%d mode=%d x=%.17g y=%.17g\n", semi_snap.snapped ? 1 : 0,
                static_cast<int>(semi_snap.mode), semi_snap.point.x, semi_snap.point.y);

    CadDatabase db;
    const std::uint64_t id = db.add_polyline({{0.0, 0.0}, {2.0, 0.0}}, {1.0, 0.0}, false);
    std::printf("add_semi id_ok=%d err=%d\n", (id != 0) ? 1 : 0, static_cast<int>(db.last_error()));
    if (id != 0) {
        const CadEntity* stored = db.get_entity(id);
        if (stored != nullptr) {
            const std::vector<GripPoint> grips = grip_points(*stored);
            std::printf("stretch_grips n=%zu\n", grips.size());
            if (grips.size() >= 3) {
                std::printf("stretch_grip_mid x=%.17g y=%.17g\n", grips[2].position.x,
                            grips[2].position.y);
                const StretchResult same = db.stretch_grip(id, grips[2], grips[2].position);
                std::printf("stretch_same result=%d\n", static_cast<int>(same));
                const CadEntity* after = db.get_entity(id);
                if (after != nullptr && after->points().size() >= 2) {
                    std::printf("stretch_same_p1 x=%.17g y=%.17g\n", after->points()[0].x,
                                after->points()[0].y);
                    std::printf("stretch_same_p2 x=%.17g y=%.17g\n", after->points()[1].x,
                                after->points()[1].y);
                }
            }
        }
    }
    CadDatabase db_nan;
    const std::uint64_t bad =
        db_nan.add_polyline({{0.0, 0.0}, {2.0, 0.0}}, {kQNaN, 0.0}, false);
    std::printf("add_nan id_ok=%d err=%d\n", (bad != 0) ? 1 : 0,
                static_cast<int>(db_nan.last_error()));

    scan_residue("/tmp/nscad-plan/ga-bulge-arc-1/plan-v3.md");
    return 0;
}
