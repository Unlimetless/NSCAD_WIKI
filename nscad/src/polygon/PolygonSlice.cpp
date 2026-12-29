// PolygonSlice.cpp - Polygon2D half-plane slicing by an infinite line.
//
// Public entry points:
//   slice             - splits a valid polygon along the line through p1 and p2
//
// Internal steps / helpers (in file order):
//   none
//
// Shared with: none
// Tests: tests/geometry/polygon_slice.cpp, tests/input_gate/polygon_validation.cpp
// Contract: returns empty on invalid polygon or degenerate/non-finite cutter line; returns original if unsplit.
#include "nscad/geometry.hpp"
#include "nscad/polygon_slice.hpp"
#include "nscad/precision.hpp"
#include "internal/loop_width.hpp"
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <utility>
#include <vector>

namespace nscad::kernel {

std::vector<Polygon2D> slice(const Polygon2D& polygon, const Point2D& p1, const Point2D& p2) {
    // An invalid polygon has no slice result.
    if (polygon.validate() != KernelError::None) {
        return {};
    }
    // A non-finite cutter line is rejected.
    if (!std::isfinite(p1.x) || !std::isfinite(p1.y) ||
        !std::isfinite(p2.x) || !std::isfinite(p2.y)) {
        return {};
    }
    // A zero-length cutter line is rejected (empty result).
    if (p1.nearly_equals(p2, policy::GEOMETRIC_EPS)) {
        return {};
    }
    const size_t n = polygon.vertices.size();
    if (n < 3) {
        return {};
    }
    const Point2D dir = p2 - p1;
    const double dir_len = dir.length();
    if (dir_len <= policy::GEOMETRIC_EPS) {
        return {};
    }

    const Point2D norm{-dir.y / dir_len, dir.x / dir_len};

    std::vector<double> dists(n);
    bool has_pos = false;
    bool has_neg = false;
    for (size_t i = 0; i < n; ++i) {
        dists[i] = (polygon.vertices[i] - p1).dot(norm);
        if (dists[i] > policy::GEOMETRIC_EPS) has_pos = true;
        if (dists[i] < -policy::GEOMETRIC_EPS) has_neg = true;
    }

    if (!has_pos || !has_neg) {
        return { polygon };
    }

    auto clip_halfplane = [&](bool keep_positive) -> Polygon2D {
        std::vector<Point2D> out;
        out.reserve(n + 2);
        for (size_t i = 0; i < n; ++i) {
            const size_t next = (i + 1) % n;
            const Point2D& c = polygon.vertices[i];
            const Point2D& nxt = polygon.vertices[next];
            const double dc = dists[i];
            const double dn = dists[next];

            const bool c_in = keep_positive ? (dc >= -policy::GEOMETRIC_EPS) : (dc <= policy::GEOMETRIC_EPS);
            const bool n_in = keep_positive ? (dn >= -policy::GEOMETRIC_EPS) : (dn <= policy::GEOMETRIC_EPS);

            if (c_in && n_in) {
                out.push_back(nxt);
            } else if (c_in && !n_in) {
                const double denom = dc - dn;
                const double t = (std::abs(denom) > policy::DENOM_EPS)
                                     ? std::clamp(dc / denom, 0.0, 1.0)
                                     : 0.5;
                out.push_back(c + (nxt - c) * t);
            } else if (!c_in && n_in) {
                const double denom = dc - dn;
                const double t = (std::abs(denom) > policy::DENOM_EPS)
                                     ? std::clamp(dc / denom, 0.0, 1.0)
                                     : 0.5;
                out.push_back(c + (nxt - c) * t);
                out.push_back(nxt);
            }
        }

        std::vector<Point2D> cleaned;
        cleaned.reserve(out.size());
        for (const auto& pt : out) {
            if (cleaned.empty() || cleaned.back().distance_to_sq(pt) > policy::MIN_LEN_SQ) {
                cleaned.push_back(pt);
            }
        }
        if (cleaned.size() > 1 && cleaned.front().distance_to_sq(cleaned.back()) <= policy::MIN_LEN_SQ) {
            cleaned.pop_back();
        }

        Polygon2D poly(std::move(cleaned));
        if (poly.size() >= 3 && poly.area() > policy::MIN_LEN_SQ &&
            !detail::thinner_than_width_cut(poly.vertices)) {
            return poly;
        }
        return Polygon2D{};
    };

    Polygon2D p_pos = clip_halfplane(true);
    Polygon2D p_neg = clip_halfplane(false);

    std::vector<Polygon2D> result;
    if (!p_pos.empty()) result.push_back(std::move(p_pos));
    if (!p_neg.empty()) result.push_back(std::move(p_neg));

    return result;
}


} // namespace nscad::kernel
