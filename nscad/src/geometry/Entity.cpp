// NSCAD 2D CAD Kernel - CadEntity::bounds (SRP: one file, one
// responsibility - per-type axis-aligned bounding box computation).
// Owns CadEntity::bounds() for every entity type; routes INSERT sub-
// entities through CadDatabase::expand_insert_bounds. No entity
// creation, no database state.
#include "nscad/entities.hpp"
#include "nscad/database.hpp"
#include "nscad/dimensions.hpp"
#include "nscad/geometry.hpp"
#include "nscad/math.hpp"
#include "nscad/mtext.hpp"
#include "nscad/precision.hpp"
#include "internal/angle_reduce.hpp"
#include <algorithm>
#include <cmath>

namespace nscad::kernel {

// CadEntity::bounds - single-responsibility module
// PHASE B.1). All entity-type AABB logic lives here; no entity is created
// elsewhere. Database INSERT sub-entities route through CadDatabase::expand
// _insert_bounds (depth-capped, cycle-safe; see src/block/BlockResolve.cpp).
Bounds2D CadEntity::bounds(const CadDatabase* db) const noexcept {
    Bounds2D b;
    switch (type()) {
        case EntityType::Line:
            b.expand(start_pt());
            b.expand(end_pt());
            break;

        case EntityType::Polyline: {
            for (const auto& pt : points()) {
                b.expand(pt);
            }
            const std::size_t n = points().size();
            if (n >= 2 && !bulges().empty()) {
                const std::size_t seg_count = is_closed() ? n : (n - 1);
                for (std::size_t i = 0; i < seg_count; ++i) {
                    const double bg = (i < bulges().size()) ? bulges()[i] : 0.0;
                    // The chord box unless the segment is an arc
                    // (Geometry::bulge_kind); no bulge threshold of its own.
                    b.expand(Geometry::arc_segment_bounds(points()[i], points()[(i + 1) % n], bg));
                }
            }
            break;
        }

        case EntityType::Circle:
            b.expand(Point2D{center_pt().x - radius(), center_pt().y - radius()});
            b.expand(Point2D{center_pt().x + radius(), center_pt().y + radius()});
            break;

        case EntityType::Arc: {
            const double norm_start = Geometry::normalize_angle(start_angle());
            const double norm_end = Geometry::normalize_angle(end_angle());
            double span = norm_end - norm_start;
            if (span < 0.0) {
                span += TWO_PI;
            }

            // Defensive: a zero-span (or numerically full-turn) arc resolves
            // as a FULL CIRCLE instead of collapsing to a single point.
            if (span <= policy::ANGLE_EPS) {
                b.expand(Point2D{center_pt().x - radius(), center_pt().y - radius()});
                b.expand(Point2D{center_pt().x + radius(), center_pt().y + radius()});
                break;
            }

            // Arc start and end points
            double sin_s = 0.0;
            double cos_s = 0.0;
            detail::sincos_reduced(start_angle(), sin_s, cos_s);
            b.expand(Point2D{center_pt().x + radius() * cos_s,
                             center_pt().y + radius() * sin_s});

            double sin_e = 0.0;
            double cos_e = 0.0;
            detail::sincos_reduced(end_angle(), sin_e, cos_e);
            b.expand(Point2D{center_pt().x + radius() * cos_e,
                             center_pt().y + radius() * sin_e});

            // Cardinals use radian sincos of 0, pi/2, pi, and 3*pi/2.
            // cos(fl(pi/2)) is the residual 0x3c91a62633145c07, not exact 0.
            // Cardinal directions swept by the arc: 0, pi/2, pi, 3pi/2
            const double cardinals[4] = {0.0, PI * 0.5, PI, PI * 1.5};
            for (double c : cardinals) {
                double test_c = c;
                if (test_c < norm_start) {
                    test_c += TWO_PI;
                }
                if (test_c >= norm_start && test_c <= norm_start + span) {
                    double sin_c = 0.0;
                    double cos_c = 0.0;
                    math::sincos(c, sin_c, cos_c);
                    b.expand(Point2D{center_pt().x + radius() * cos_c,
                                     center_pt().y + radius() * sin_c});
                }
            }
            break;
        }

        case EntityType::MText:
            for (const CadEntity& line : MText::explode(*this)) {
                b.expand(line.bounds(nullptr));
            }
            if (b.is_empty()) b.expand(insert_pt());
            break;

        case EntityType::Text: {
            // Estimated text box: ALL 4 corners of the rotated rectangle.
            // Width heuristic: TEXT_WIDTH_FACTOR * text height per byte (ASCII-oriented
            // byte count, matches AutoCAD convention; no Unicode awareness).
            const double est_width = static_cast<double>(text_value().size()) * text_height() * MText::TEXT_WIDTH_FACTOR;
            double sin_r = 0.0;
            double cos_r = 0.0;
            detail::sincos_reduced(rotation_rad(), sin_r, cos_r);
            const Point2D u{cos_r, sin_r};   // baseline direction
            const Point2D n{-sin_r, cos_r};  // up direction

            // Honor horizontal and vertical alignment to place the text box accurately
            double x0 = 0.0;
            switch (text_halign()) {
                case TextHAlign::Left:   x0 = 0.0; break;
                case TextHAlign::Center: x0 = -0.5 * est_width; break;
                case TextHAlign::Right:  x0 = -est_width; break;
            }

            double y0 = 0.0;
            switch (text_valign()) {
                case TextVAlign::Baseline:
                case TextVAlign::Bottom: y0 = 0.0; break;
                case TextVAlign::Middle: y0 = -0.5 * text_height(); break;
                case TextVAlign::Top:    y0 = -text_height(); break;
            }

            const Point2D bl = insert_pt() + u * x0 + n * y0;
            b.expand(bl);
            b.expand(bl + u * est_width);
            b.expand(bl + n * text_height());
            b.expand(bl + u * est_width + n * text_height());
            break;
        }

        case EntityType::Dimension: {
            if (dim_type() == DimensionType::Ordinate) {
                b.expand(origin1());
                b.expand(origin2());
                const Point2D knee = (ordinate_axis() == OrdinateAxis::X)
                    ? Point2D{origin1().x, origin2().y}
                    : Point2D{origin2().x, origin1().y};
                b.expand(knee);
                if (const auto& placed = text_pt()) b.expand(*placed);
                break;
            }
            b.expand(dim_p1());
            b.expand(dim_p2());
            if (const auto& placed = text_pt()) {
                b.expand(*placed);
            }
            // Expand bounds to include calculated extension lines, ticks, and text
            if (!dim_p1().nearly_equals(dim_p2())) {
                const Point2D eff_pt = text_pt().value_or((dim_p1() + dim_p2()) * 0.5);
                const auto dg = Dimension::calculate(dim_p1(), dim_p2(), eff_pt);
                b.expand(dg.dim_line_start);
                b.expand(dg.dim_line_end);
                b.expand(dg.ext1_start);
                b.expand(dg.ext1_end);
                b.expand(dg.ext2_start);
                b.expand(dg.ext2_end);
                b.expand(dg.tick1_start);
                b.expand(dg.tick1_end);
                b.expand(dg.tick2_start);
                b.expand(dg.tick2_end);
                b.expand(dg.text_position);
            }
            break;
        }

        case EntityType::Ellipse: {
            const double a_len = major_axis().length();
            if (policy::is_zero(a_len)) {
                b.expand(center_pt());
                break;
            }
            const double b_len = a_len * axis_ratio();
            const Point2D minor_vec{-major_axis().y * axis_ratio(), major_axis().x * axis_ratio()};

            const double phi = math::atan2(major_axis().y, major_axis().x);
            double ss = 0.0;
            double cc = 0.0;
            math::sincos(phi, ss, cc);
            const double hw = std::sqrt(a_len * a_len * cc * cc + b_len * b_len * ss * ss);
            const double hh = std::sqrt(a_len * a_len * ss * ss + b_len * b_len * cc * cc);

            const double ns = Geometry::normalize_angle(start_angle());
            const double ne = Geometry::normalize_angle(end_angle());
            double span = ne - ns;
            if (span < 0.0) {
                span += TWO_PI;
            }

            // Full ellipse (or numerically full turn)
            if (span <= policy::ANGLE_EPS || span >= TWO_PI - policy::ANGLE_EPS) {
                b.expand(Point2D{center_pt().x - hw, center_pt().y - hh});
                b.expand(Point2D{center_pt().x + hw, center_pt().y + hh});
                break;
            }

            // Partial ellipse: start and end points always bound the arc
            double sin_s = 0.0;
            double cos_s = 0.0;
            detail::sincos_reduced(start_angle(), sin_s, cos_s);
            double sin_e = 0.0;
            double cos_e = 0.0;
            detail::sincos_reduced(end_angle(), sin_e, cos_e);
            const Point2D ps = center_pt() + major_axis() * cos_s + minor_vec * sin_s;
            const Point2D pe = center_pt() + major_axis() * cos_e + minor_vec * sin_e;
            b.expand(ps);
            b.expand(pe);

            // Analytic extrema of parametric ellipse P(t) = C + u*cos(t) + v*sin(t):
            // dx/dt = 0 => tan(t) = v.x / u.x => tx1 = atan2(v.x, u.x), tx2 = tx1 + PI
            // dy/dt = 0 => tan(t) = v.y / u.y => ty1 = atan2(v.y, u.y), ty2 = ty1 + PI
            const double tx1 = math::atan2(minor_vec.x, major_axis().x);
            const double tx2 = tx1 + PI;
            const double ty1 = math::atan2(minor_vec.y, major_axis().y);
            const double ty2 = ty1 + PI;

            const double candidates[4] = {tx1, tx2, ty1, ty2};
            for (double c : candidates) {
                double test_c = Geometry::normalize_angle(c);
                if (test_c < ns) {
                    test_c += TWO_PI;
                }
                if (test_c >= ns && test_c <= ns + span) {
                    double sin_c = 0.0;
                    double cos_c = 0.0;
                    math::sincos(c, sin_c, cos_c);
                    b.expand(center_pt() + major_axis() * cos_c + minor_vec * sin_c);
                }
            }
            break;
        }

        case EntityType::Insert:
            // Resolved through the block table (depth-capped, cycle-safe).
            if (db != nullptr) {
                db->expand_insert_bounds(*this, b);
            } else {
                b.expand(insert_pt());
            }
            break;

        case EntityType::Leader: {
            for (const auto& pt : points()) b.expand(pt);
            for (const auto& tip : leader_tips()) b.expand(tip);
            auto expand_arrow = [&](const Point2D& tip, const Point2D& toward) {
                const Point2D delta = toward - tip;
                const double len = delta.length();
                if (len <= policy::GEOMETRIC_EPS || arrow_size() <= policy::GEOMETRIC_EPS) return;
                const Point2D u = delta / len;
                const Point2D n{-u.y, u.x};
                const Point2D base = tip + u * arrow_size();
                const double half = arrow_size() / 6.0;
                b.expand(base + n * half);
                b.expand(base - n * half);
            };
            if (points().size() >= 2) {
                expand_arrow(points()[0], points()[1]);
                const Point2D& knee = points()[points().size() - 2];
                for (const auto& tip : leader_tips()) expand_arrow(tip, knee);
            }
            if (!text_value().empty() && !points().empty()) {
                const double h = text_height();
                const double w = std::max(1.0, static_cast<double>(text_value().size())) *
                                 h * MText::TEXT_WIDTH_FACTOR;
                const Point2D& end = points().back();
                b.expand({end.x + w, end.y + h});
                b.expand({end.x - w, end.y - h});
            }
            break;
        }

        case EntityType::Hatch:
            for (const auto& shape : hatch().boundary_loops) {
                b.expand(shape.outer.bounds());
            }
            if (b.is_empty() && db != nullptr) {
                for (uint64_t bid : hatch().boundary_ids) {
                    const auto* bent = db->get_entity(bid);
                    // A hatch is a fill, never a boundary. Skipping hatch
                    // boundaries removes self references and cycles, so bounds() cannot
                    // recurse without end.
                    // An INSERT is not a boundary either: its bounds walk the
                    // block, a hatch in that block may list the same INSERT, and the
                    // block depth cap restarted at zero on every such hop. Only
                    // self-contained geometry (bounds never consult the database)
                    // counts, so this lookup is one level deep.
                    if (bent != nullptr && bent->type() != EntityType::Hatch &&
                        bent->type() != EntityType::Insert) {
                        b.expand(bent->bounds(db));
                    }
                }
            }
            break;
    }
    return b;
}

} // namespace nscad::kernel
