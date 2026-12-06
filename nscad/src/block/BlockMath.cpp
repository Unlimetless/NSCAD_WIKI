// NSCAD 2D CAD Kernel - INTERNAL block math implementation.
#include "nscad/dimensions.hpp"
#include "nscad/entities.hpp"
#include "nscad/geometry.hpp"
#include "nscad/math.hpp"
#include "nscad/transform2d.hpp"
#include "nscad/policy.hpp"
#include "internal/angle_reduce.hpp"
#include "internal/block_resolve.hpp"
#include <algorithm>
#include <cmath>
#include <functional>

namespace nscad::kernel {
namespace detail {

// Singular values of the linear part L, and the output-frame major axis.
// E = L^T L; its eigenvector v1 is the input-frame right singular vector.
// The major direction is the left singular vector u1 = normalize(L * v1).
struct Svd2D {
    double s1{0.0}, s2{0.0};   // s1 >= s2 >= 0 (singular values of linear L)
    Point2D u1{1.0, 0.0};      // major direction (unit), output frame
};

inline Svd2D svd_linear(const Transform2D& m) noexcept {
    const double a = m.m00();
    const double c = m.m01();
    const double b = m.m10();
    const double d = m.m11();

    const double e11 = a * a + b * b;
    const double e12 = a * c + b * d;
    const double e22 = c * c + d * d;
    const double tr = e11 + e22;
    const double detE = std::max(0.0, e11 * e22 - e12 * e12);
    const double disc = std::sqrt(std::max(0.0, tr * tr * 0.25 - detE));
    const double l1 = tr * 0.5 + disc;
    const double l2 = tr * 0.5 - disc;
    const double s1 = std::sqrt(std::max(0.0, l1));
    const double s2 = std::sqrt(std::max(0.0, l2));

    // v1 is a unit eigenvector of E for l1, in the input frame.
    // e12 == 0 (every R*S, and every axis-aligned scale) keeps the
    // axis branch, so those results stay bitwise identical. When
    // {e12, l1-e11} is longer than GEOMETRIC_EPS it is divided the
    // way Point2D::normalized() divides it. A shorter vector is not
    // a zero direction: normalized() would return (0, 0) and the
    // major axis would collapse. Take the longer of
    // {e12, l1-e11} and {l1-e22, e12} and divide by hypot, with no
    // absolute floor. Fall back to an axis only when the matrix is
    // isotropic or both candidates vanish.
    Point2D v1;
    if (!(std::abs(e12) > policy::UNDERFLOW_EPS)) {
        v1 = (e11 >= e22) ? Point2D{1.0, 0.0} : Point2D{0.0, 1.0};
    } else {
        const double ax = e12;
        const double ay = l1 - e11;
        const double alen = std::sqrt(ax * ax + ay * ay);
        if (alen > policy::GEOMETRIC_EPS) {
            v1 = Point2D{ax / alen, ay / alen};
        } else {
            const double bx = l1 - e22;
            const double by = e12;
            const double ahyp = math::hypot(ax, ay);
            const double blen = math::hypot(bx, by);
            double vx = ax;
            double vy = ay;
            double vlen = ahyp;
            if (blen > ahyp) {
                vx = bx;
                vy = by;
                vlen = blen;
                if (ax * bx + ay * by < 0.0) {
                    vx = -vx;
                    vy = -vy;
                }
            }
            const bool isotropic = s1 <= policy::GEOMETRIC_EPS ||
                std::abs(s1 - s2) <= policy::PARALLEL_REL_TOL * s1;
            if (isotropic || !std::isfinite(vlen) || !(vlen > 0.0)) {
                v1 = (e11 >= e22) ? Point2D{1.0, 0.0} : Point2D{0.0, 1.0};
            } else {
                v1 = Point2D{vx / vlen, vy / vlen};
            }
        }
    }
    // Rank 0 has no image direction; keep the input-frame vector.
    const Point2D lv = m.transform_vector(v1);
    const double lv_len = math::hypot(lv.x, lv.y);
    Point2D u1 = v1;
    if (std::isfinite(lv_len) && lv_len > 0.0) {
        u1 = Point2D{lv.x / lv_len, lv.y / lv_len};
    }
    return {s1, s2, u1};
}

inline bool uniform_linear(const Transform2D& m) noexcept {
    const Svd2D sv = svd_linear(m);
    return sv.s1 <= policy::GEOMETRIC_EPS || std::abs(sv.s1 - sv.s2) <= policy::PARALLEL_REL_TOL * sv.s1;
}

inline double ellipse_param(const Point2D& v, const Point2D& u1,
                            double s1, double s2) noexcept {
    if (!(s1 > 0.0) || !(s2 > 0.0)) { return 0.0; }
    const Point2D u2{-u1.y, u1.x};
    return math::atan2(v.dot(u2) / s2, v.dot(u1) / s1);
}

CadEntity transform_entity(const CadEntity& sub, const Transform2D& m) {
    CadEntity out = sub;
    out.id = 0;   // enforce id = 0 explode contract
    const double rot = math::atan2(m.m10(), m.m00());
    const Svd2D sv = svd_linear(m);
    const double det = m.determinant();
    switch (sub.type()) {
        case EntityType::Line:
            out.start_pt() = m.transform(sub.start_pt());
            out.end_pt() = m.transform(sub.end_pt());
            break;
        case EntityType::Polyline:
            for (auto& p : out.points()) {
                p = m.transform(p);
            }
            // Negate bulges under reflection/mirroring to preserve correct curve direction
            if (det < 0.0) {
                for (auto& b : out.bulges()) {
                    b = -b;
                }
            }
            break;
        case EntityType::Circle:
            out.center_pt() = m.transform(sub.center_pt());
            if (uniform_linear(m)) {
                out.radius() = sv.s1 * sub.radius();
            } else {
                out.become(EntityType::Ellipse);
                out.major_axis() = sv.u1 * (sv.s1 * sub.radius());
                out.axis_ratio() = (sv.s1 > 0.0) ? sv.s2 / sv.s1 : 1.0;
                out.start_angle() = 0.0;
                out.end_angle() = 0.0;
            }
            break;
        case EntityType::Arc:
            out.center_pt() = m.transform(sub.center_pt());
            if (uniform_linear(m)) {
                out.radius() = sv.s1 * sub.radius();
                const double arot = math::atan2(m.m10(), m.m00());
                if (det >= 0.0) {
                    out.start_angle() = Geometry::normalize_angle(arot + sub.start_angle());
                    out.end_angle()   = Geometry::normalize_angle(arot + sub.end_angle());
                } else {
                    out.start_angle() = Geometry::normalize_angle(arot - sub.end_angle());
                    out.end_angle()   = Geometry::normalize_angle(arot - sub.start_angle());
                }
            } else {
                out.become(EntityType::Ellipse);
                out.major_axis() = sv.u1 * (sv.s1 * sub.radius());
                out.axis_ratio() = (sv.s1 > 0.0) ? sv.s2 / sv.s1 : 1.0;
                double ss = 0.0;
                double cs = 0.0;
                math::sincos(detail::reduce_large_angle(sub.start_angle()), ss, cs);
                double se = 0.0;
                double ce = 0.0;
                math::sincos(detail::reduce_large_angle(sub.end_angle()), se, ce);
                const Point2D rs = m.transform_vector(Point2D{sub.radius() * cs,
                                                             sub.radius() * ss});
                const Point2D re = m.transform_vector(Point2D{sub.radius() * ce,
                                                             sub.radius() * se});
                const double ts = ellipse_param(rs, sv.u1, sv.s1, sv.s2);
                const double te = ellipse_param(re, sv.u1, sv.s1, sv.s2);
                if (det >= 0.0) {
                    out.start_angle() = Geometry::normalize_angle(ts);
                    out.end_angle()   = Geometry::normalize_angle(te);
                } else {
                    out.start_angle() = Geometry::normalize_angle(te);
                    out.end_angle()   = Geometry::normalize_angle(ts);
                }
            }
            break;
        case EntityType::MText:
            out.mtext_width() *= sv.s1;
            [[fallthrough]];
        case EntityType::Text:
            out.insert_pt() = m.transform(sub.insert_pt());
            // Keep the label inside a half turn, the same rule dimension text
            // uses, so a symbol turned 180 degrees does not print upside down.
            {
                double angle = sub.rotation_rad() + rot;
                // One-step fold into (-PI, PI]; a loop never ends for a huge
                // finite angle because subtracting TWO_PI no longer changes it.
                angle = Geometry::normalize_angle(angle);   // [0, TWO_PI)
                if (angle > PI) angle -= TWO_PI;            // (-PI, PI]
                if (angle > PI * 0.5 + policy::ANGLE_EPS) {
                    angle -= PI;
                } else if (angle < -PI * 0.5 - policy::ANGLE_EPS) {
                    angle += PI;
                }
                out.rotation_rad() = angle;
            }
            out.text_height() *= sv.s1;
            break;
        case EntityType::Dimension:
            out.dim_p1() = m.transform(sub.dim_p1());
            out.dim_p2() = m.transform(sub.dim_p2());
            out.origin1() = m.transform(sub.origin1());
            out.origin2() = m.transform(sub.origin2());
            if (const auto& placed = sub.text_pt()) {
                out.text_pt() = m.transform(*placed);
            }
            out.has_custom_text_rotation() = sub.has_custom_text_rotation();
            out.ordinate_datum() = m.transform(sub.ordinate_datum());
            if (sub.dim_type() == DimensionType::Ordinate) {
                out.measured_value() = ordinate_value(out.ordinate_datum(), out.origin1(), sub.ordinate_axis());
            } else {
                out.measured_value() = out.dim_p1().distance_to(out.dim_p2());
            }
            if (sub.text_is_auto()) {
                out.text_override() = Dimension::format_auto_text(sub.dim_type(),
                                                                out.measured_value(),
                                                                sub.dim_precision(),
                                                                sub.dim_unit_suffix());
            }
            break;
        case EntityType::Ellipse: {
            const Transform2D ell(sub.major_axis().x, -sub.major_axis().y * sub.axis_ratio(), 0.0,
                                  sub.major_axis().y, sub.major_axis().x * sub.axis_ratio(), 0.0);
            const Transform2D comp = m * ell;
            const Svd2D csv = svd_linear(comp);
            const double detc = comp.determinant();
            out.center_pt() = m.transform(sub.center_pt());
            out.major_axis() = csv.u1 * csv.s1;
            out.axis_ratio() = (csv.s1 > 0.0) ? csv.s2 / csv.s1 : 1.0;
            double ss = 0.0;
            double cs = 0.0;
            math::sincos(detail::reduce_large_angle(sub.start_angle()), ss, cs);
            double se = 0.0;
            double ce = 0.0;
            math::sincos(detail::reduce_large_angle(sub.end_angle()), se, ce);
            const Point2D rs = comp.transform_vector(Point2D{cs, ss});
            const Point2D re = comp.transform_vector(Point2D{ce, se});
            const double ts = ellipse_param(rs, csv.u1, csv.s1, csv.s2);
            const double te = ellipse_param(re, csv.u1, csv.s1, csv.s2);
            if (detc >= 0.0) {
                out.start_angle() = Geometry::normalize_angle(ts);
                out.end_angle()   = Geometry::normalize_angle(te);
            } else {
                out.start_angle() = Geometry::normalize_angle(te);
                out.end_angle()   = Geometry::normalize_angle(ts);
            }
            break;
        }
        case EntityType::Insert:
            // Sub-INSERTs are intentionally a no-op here. Affine composition is
            // handled upstream by BlockResolve::resolve_walk via recursion.
            break;
        case EntityType::Leader:
            for (auto& pt : out.points()) pt = m.transform(pt);
            for (auto& tip : out.leader_tips()) tip = m.transform(tip);
            out.text_height() *= sv.s1;
            out.arrow_size() *= sv.s1;
            break;
        case EntityType::Hatch: {
            out.hatch() = sub.hatch();
            for (auto& shape : out.hatch().boundary_loops) {
                for (auto& pt : shape.outer.vertices) {
                    pt = m.transform(pt);
                }
                for (auto& hole : shape.holes) {
                    for (auto& pt : hole.vertices) {
                        pt = m.transform(pt);
                    }
                }
            }
            out.hatch().angle_rad = Geometry::normalize_angle(sub.hatch().angle_rad + rot);
            out.hatch().scale *= sv.s1;
            break;
        }
    }
    return out;
}

// Moved out of src/block/BlockResolve.cpp's recursive walk: the CadEntity
// lives in this frame, which is popped before the walk recurses again. A
// separate translation unit keeps it from being inlined into the walk.
// The inheritance rules are the ones of the former apply_inheritance.
void emit_resolved(const CadEntity& sub, const Transform2D& m,
                   const InheritedAttrs& inh,
                   const std::function<void(const CadEntity&)>& emit) {
    CadEntity resolved = transform_entity(sub, m);
    if (resolved.layer == "0") {
        resolved.layer = *inh.layer;
    }
    if (resolved.color_rgb == COLOR_BYBLOCK) {
        resolved.color_rgb = inh.color_rgb;
    }
    if (line_weight_is_byblock(resolved.line_weight)) {
        resolved.line_weight = inh.line_weight;
    }
    if (resolved.line_type == "BYBLOCK") {
        resolved.line_type = *inh.line_type;
    }
    emit(resolved);
}

} // namespace detail
} // namespace nscad::kernel
