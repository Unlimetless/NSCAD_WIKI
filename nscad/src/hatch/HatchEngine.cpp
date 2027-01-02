// NSCAD 2D CAD Kernel - Hatch Engine Implementation (FAZ 6)
#include "nscad/hatch.hpp"
#include "nscad/math.hpp"
#include "nscad/checked_cast.hpp"
#include "nscad/limits.hpp"
#include "nscad/precision.hpp"
#include "internal/ascii_utils.hpp"
#include "internal/hatch_curve.hpp"
#include <algorithm>
#include <cmath>
#include <limits>
#include <vector>

namespace nscad::kernel {

PatternTable::PatternTable() {
    init_builtin_patterns();
}

const PatternTable& PatternTable::instance() noexcept {
    static const PatternTable table;
    return table;
}

void PatternTable::init_builtin_patterns() {
    // 1. SOLID
    {
        HatchPattern solid;
        solid.name = "SOLID";
        solid.type = HatchPatternType::Solid;
        patterns_["SOLID"] = std::move(solid);
    }

    // 2. ANSI31: 45-degree simple iron/general section hatch (spacing 3.175 mm)
    {
        HatchPattern p;
        p.name = "ANSI31";
        p.type = HatchPatternType::Predefined;
        HatchLine line;
        line.angle_rad = PI * 0.25; // 45 deg
        line.origin = {0.0, 0.0};
        line.offset = {0.0, 3.175};
        p.lines.push_back(line);
        patterns_["ANSI31"] = std::move(p);
    }

    // 3. ANSI32: 45-degree steel / paired lines
    {
        HatchPattern p;
        p.name = "ANSI32";
        p.type = HatchPatternType::Predefined;
        HatchLine l1;
        l1.angle_rad = PI * 0.25;
        l1.origin = {0.0, 0.0};
        l1.offset = {0.0, 6.35};
        p.lines.push_back(l1);

        HatchLine l2;
        l2.angle_rad = PI * 0.25;
        l2.origin = {0.0, 1.5875};
        l2.offset = {0.0, 6.35};
        p.lines.push_back(l2);
        patterns_["ANSI32"] = std::move(p);
    }

    // 4. ANSI37: 45-degree / 135-degree crosshatch
    {
        HatchPattern p;
        p.name = "ANSI37";
        p.type = HatchPatternType::Predefined;
        HatchLine l1;
        l1.angle_rad = PI * 0.25;
        l1.origin = {0.0, 0.0};
        l1.offset = {0.0, 3.175};
        p.lines.push_back(l1);

        HatchLine l2;
        l2.angle_rad = PI * 0.75;
        l2.origin = {0.0, 0.0};
        l2.offset = {0.0, 3.175};
        p.lines.push_back(l2);
        patterns_["ANSI37"] = std::move(p);
    }

    // 5. GRID: 0-degree and 90-degree orthogonal grid (spacing 5.0)
    {
        HatchPattern p;
        p.name = "GRID";
        p.type = HatchPatternType::Predefined;
        HatchLine l1;
        l1.angle_rad = 0.0;
        l1.origin = {0.0, 0.0};
        l1.offset = {0.0, 5.0};
        p.lines.push_back(l1);

        HatchLine l2;
        l2.angle_rad = PI * 0.5;
        l2.origin = {0.0, 0.0};
        l2.offset = {0.0, 5.0};
        p.lines.push_back(l2);
        patterns_["GRID"] = std::move(p);
    }
}

bool PatternTable::has(const std::string& name) const noexcept {
    for (const auto& [k, _] : patterns_) {
        if (detail::ascii_equals_ci(k, name)) return true;
    }
    return false;
}

const HatchPattern* PatternTable::get(const std::string& name) const noexcept {
    for (const auto& [k, pat] : patterns_) {
        if (detail::ascii_equals_ci(k, name)) return &pat;
    }
    return nullptr;
}

HatchResult compute_hatch_fill(const HatchKernel& hk) noexcept {
    HatchResult res;

    // Collect all loops (outer boundaries + inner holes) and compute overall extent.
    // curve_loops, when present, is the lossless source; fill still uses the
    // tessellated chord view until the arrangement engine accepts arcs.
    std::vector<PolygonWithHoles> tess_view;
    const std::vector<PolygonWithHoles>* shapes = &hk.boundary_loops;
    if (!hk.curve_loops.empty()) {
        tess_view.reserve(hk.curve_loops.size());
        for (const CurveRegion& src : hk.curve_loops) {
            if (const KernelError curve_err = detail::curve_region_error(src); curve_err != KernelError::None) {
                res.error = curve_err;
                return res;
            }
            PolygonWithHoles shape;
            if (!detail::tessellate_curve_region(src, shape)) {
                res.error = KernelError::DegeneratePolygon;
                return res;
            }
            tess_view.push_back(std::move(shape));
        }
        shapes = &tess_view;
    }
    std::vector<Polygon2D> loops;
    for (const auto& shape : *shapes) {
        if (!shape.outer.empty()) {
            // Every non-empty boundary loop (outer or hole) must be
            // valid; the first failure is the reported reason.
            const KernelError outer_err = shape.outer.validate();
            if (outer_err != KernelError::None) {
                res.error = outer_err;
                return res;
            }
            res.extent.expand(shape.outer.bounds());
            loops.push_back(shape.outer);
        }
        for (const auto& hole : shape.holes) {
            if (!hole.empty()) {
                const KernelError hole_err = hole.validate();
                if (hole_err != KernelError::None) {
                    res.error = hole_err;
                    return res;
                }
                loops.push_back(hole);
            }
        }
    }

    if (loops.empty()) {
        // No boundary at all: there is nothing to fill, and that is
        // reported as a degenerate polygon.
        res.error = KernelError::DegeneratePolygon;
        return res;
    }

    // 1. SOLID Hatch handling
    if (hk.is_solid()) {
        res.is_solid = true;
        // The solid fill must report the rule and the validated
        // boundary loops, so a renderer knows which region to paint.
        res.rule = hk.rule;
        res.fill_loops = loops;
        return res;
    }

    // An invalid scale is reported, never silently replaced by 1.0.
    // The check runs before the pattern lookup and matches DatabaseValidation
    // (any finite positive scale is accepted; degenerate line spacing is
    // skipped per pattern line below).
    if (!std::isfinite(hk.scale) || hk.scale <= 0.0) {
        res.error = KernelError::InvalidHatchScale;
        return res;
    }

    // 2. Patterned Hatch handling
    const PatternTable& table = PatternTable::instance();
    const HatchPattern* pat = table.get(hk.pattern_id);
    if (!pat) {
        // The requested pattern name is unknown: the empty fill is
        // explained instead of being silently empty.
        res.error = KernelError::UnknownPattern;
        return res;
    }
    if (pat->lines.empty()) {
        res.is_solid = true;
        // Same solid fill description as the SOLID pattern branch.
        res.rule = hk.rule;
        res.fill_loops = loops;
        return res;
    }

    const double scale = hk.scale;
    const double global_ang = hk.angle_rad;

    // Whole-hatch work counter (scanline x boundary edge tests).
    std::size_t edge_tests = 0;

    for (const auto& line : pat->lines) {
        if (res.output_capped) {
            break;
        }
        const double eff_angle = Geometry::normalize_angle(line.angle_rad + global_ang);
        const double spacing = line.offset.y * scale;
        if (spacing <= policy::GEOMETRIC_EPS) {
            continue;
        }

        double cos_neg = 0.0;
        double sin_neg = 0.0;
        math::sincos(-eff_angle, sin_neg, cos_neg);

        // Transform all loop vertices to scanline-aligned coordinate system
        std::vector<std::vector<Point2D>> rot_loops;
        rot_loops.reserve(loops.size());
        // Empty range until the first vertex.
        double y_min = std::numeric_limits<double>::infinity();
        double y_max = -std::numeric_limits<double>::infinity();

        for (const auto& loop : loops) {
            std::vector<Point2D> rot_v;
            rot_v.reserve(loop.vertices.size());
            for (const auto& pt : loop.vertices) {
                const Point2D rp{pt.x * cos_neg - pt.y * sin_neg,
                                 pt.x * sin_neg + pt.y * cos_neg};
                rot_v.push_back(rp);
                if (rp.y < y_min) y_min = rp.y;
                if (rp.y > y_max) y_max = rp.y;
            }
            rot_loops.push_back(std::move(rot_v));
        }

        if (rot_loops.empty() || y_max < y_min) {
            continue;
        }

        // Edges tested per scanline (all loops).
        std::size_t edges_per_scanline = 0;
        for (const auto& rloop : rot_loops) {
            if (rloop.size() >= 2) {
                edges_per_scanline += rloop.size();
            }
        }

        const Point2D rot_orig{line.origin.x * cos_neg - line.origin.y * sin_neg,
                               line.origin.x * sin_neg + line.origin.y * cos_neg};
        const double base_y = rot_orig.y;

        // Controlled float -> int64 conversions: an extreme
        // or non-finite scanline index must not be cast blindly (UB). When the
        // index is not representable, this pattern line is dropped instead.
        // Exact range: only scanlines inside
        // [y_min - EPS, y_max + EPS]; the cap therefore counts real scanlines.
        // The old range (floor of the lower bound, ceil of the upper bound)
        // also covered one scanline below y_min and one above y_max; those
        // two indices could never produce geometry, yet they were counted
        // against the scanline cap and then skipped inside the loop.
        int64_t k_start = 0;
        int64_t k_end   = 0;
        if (!policy::checked_ceil_to_int64((y_min - policy::GEOMETRIC_EPS - base_y) / spacing, k_start) ||
            !policy::checked_floor_to_int64((y_max + policy::GEOMETRIC_EPS - base_y) / spacing, k_end)) {
            // The dropped pattern line is reported, never
            // silently skipped.
            ++res.dropped_pattern_lines;
            continue;
        }

        // No scanline of this pattern line can hit the shape.
        if (k_end < k_start) {
            continue;
        }

        // Clamping rail to prevent denial of service from minute scales.
        // k_end - k_start can no longer overflow: both indices are inside
        // +/- 2^53, so their difference is far below the int64 range.
        // The loop is inclusive, so the line count is
        // k_end - k_start + 1; the cap is a line count.
        if (k_end - k_start >= policy::MAX_HATCH_SCANLINES_PER_PATTERN_LINE) {
            k_end = k_start + policy::MAX_HATCH_SCANLINES_PER_PATTERN_LINE - 1;
            // The clipped pattern line is reported, never
            // silently truncated.
            ++res.clipped_pattern_lines;
        }

        double cos_back = 0.0;
        double sin_back = 0.0;
        math::sincos(eff_angle, sin_back, cos_back);

        // One scanline crossing: the intersection abscissa and the
        // direction of the crossed edge (+1 up, -1 down).
        struct CrossHit {
            double x{0.0};
            int dir{0};
        };

        for (int64_t k = k_start; k <= k_end; ++k) {
            // Work cap: stop before a scanline that would exceed
            // the whole-hatch edge test budget.
            if (edges_per_scanline > policy::MAX_HATCH_EDGE_TESTS - edge_tests) {
                res.output_capped = true;
                break;
            }
            edge_tests += edges_per_scanline;

            const double scan_y = base_y + static_cast<double>(k) * spacing;
            // Defensive only: the index range is already exact.
            if (scan_y < y_min - policy::GEOMETRIC_EPS || scan_y > y_max + policy::GEOMETRIC_EPS) {
                continue;
            }

            // Find all edge crossings with horizontal scanline y = scan_y.
            // Each crossing keeps the direction of its edge (+1 when
            // the edge goes up, -1 when it goes down) so that the non-zero
            // winding rule can be evaluated. The crossing test and the
            // intersection formula are unchanged.
            std::vector<CrossHit> x_hits;
            for (const auto& rloop : rot_loops) {
                const std::size_t vn = rloop.size();
                if (vn < 2) continue;
                for (std::size_t i = 0; i < vn; ++i) {
                    const Point2D& p1 = rloop[i];
                    const Point2D& p2 = rloop[(i + 1) % vn];

                    if ((p1.y <= scan_y && p2.y > scan_y) || (p2.y <= scan_y && p1.y > scan_y)) {
                        const double t = (scan_y - p1.y) / (p2.y - p1.y);
                        const double x_int = p1.x + t * (p2.x - p1.x);
                        const int dir = (p2.y > p1.y) ? 1 : -1;
                        x_hits.push_back(CrossHit{x_int, dir});
                    }
                }
            }

            // Sorted by x only; the direction does not take part in the order.
            std::stable_sort(x_hits.begin(), x_hits.end(),
                             [](const CrossHit& a, const CrossHit& b) { return a.x < b.x; });

            // Shared emitter: maps one scanline interval back to world space
            // and records the segment. Written once so that both fill rules
            // produce exactly the same geometry for the same interval.
            const auto emit_segment = [&](double x_start, double x_end) {
                if (x_end - x_start <= policy::GEOMETRIC_EPS) {
                    return;
                }
                // Segment cap: no segment beyond the cap.
                if (res.segments.size() >= policy::MAX_HATCH_SEGMENTS) {
                    res.output_capped = true;
                    return;
                }

                // Map back to world coordinate space
                const Point2D p1_world{x_start * cos_back - scan_y * sin_back,
                                       x_start * sin_back + scan_y * cos_back};
                const Point2D p2_world{x_end   * cos_back - scan_y * sin_back,
                                       x_end   * sin_back + scan_y * cos_back};

                res.segments.push_back({p1_world, p2_world});
                res.extent.expand(p1_world);
                res.extent.expand(p2_world);
            };

            if (hk.rule == HatchRule::EvenOdd) {
                // Classical Jordan Even-Odd rule: segments between pairs [x_0, x_1], [x_2, x_3], ...
                for (std::size_t i = 0; i + 1 < x_hits.size(); i += 2) {
                    emit_segment(x_hits[i].x, x_hits[i + 1].x);
                }
            } else {
                // nonzero winding: inside where the signed crossing count
                // is not zero (standard definition, as in SVG/PostScript). Holes must have
                // the opposite orientation of their outer loop to stay empty under this rule.
                int winding = 0;
                double x_start = 0.0;
                for (const auto& hit : x_hits) {
                    if (winding == 0) {
                        x_start = hit.x;
                    }
                    winding += hit.dir;
                    if (winding == 0) {
                        emit_segment(x_start, hit.x);
                    }
                }
            }
            // Stop scanning once the segment cap was hit.
            if (res.output_capped) {
                break;
            }
        }
    }

    // A clipped or dropped pattern line is never silent.
    // Neither is a whole-hatch cap.
    res.truncated = (res.clipped_pattern_lines > 0) || (res.dropped_pattern_lines > 0) ||
                    res.output_capped;

    return res;
}

} // namespace nscad::kernel
