// PHASE F - Block transform tests split by responsibility.
// This file: SHAPE-SPECIFIC transform correctness (Circle->Ellipse, Ellipse
// bounds, mirror-arc direction). Owns one responsibility: verifying that
// the affine math produces the correct parameter mapping for non-trivial
// entity types under non-uniform scale and mirror transforms.
#include "test_framework.h"
#include "kernel.h"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <string>

using namespace nscad::kernel;

TEST_CASE(Block_CircleNonUniformScaleBecomesEllipse) {
    CadDatabase db;
    CadBlock blk;
    blk.name = "CIRC";
    CadEntity circ;
    circ.become(EntityType::Circle);
    circ.center_pt() = {1.0, 1.0};
    circ.radius() = 1.0;
    blk.entities.push_back(circ);
    ASSERT_TRUE(db.add_block(std::move(blk)));

    // Uniform scale keeps a Circle (RFC v3.0 Section0 item 2)
    uint64_t id = db.add_insert("CIRC", {10.0, 10.0}, {2.0, 2.0}, 0.0);
    auto parts = db.explode_insert(*db.get_entity(id));
    ASSERT_EQ(parts.size(), std::size_t{1});
    ASSERT_TRUE(parts[0].type() == EntityType::Circle);
    ASSERT_TRUE(parts[0].center_pt().nearly_equals(Point2D{12.0, 12.0}));
    ASSERT_NEAR(parts[0].radius(), 2.0, 1e-9);
    const Bounds2D ub = db.get_entity(id)->bounds(&db);
    ASSERT_NEAR(ub.min_pt.x, 10.0, 1e-6);
    ASSERT_NEAR(ub.max_pt.x, 14.0, 1e-6);

    // Non-uniform scale (2, 1): circle maps EXACTLY to an Ellipse
    id = db.add_insert("CIRC", {10.0, 10.0}, {2.0, 1.0}, 0.0);
    parts = db.explode_insert(*db.get_entity(id));
    ASSERT_EQ(parts.size(), std::size_t{1});
    ASSERT_TRUE(parts[0].type() == EntityType::Ellipse);
    ASSERT_TRUE(parts[0].center_pt().nearly_equals(Point2D{12.0, 11.0}));
    ASSERT_NEAR(parts[0].major_axis().length(), 2.0, 1e-9);
    ASSERT_NEAR(parts[0].axis_ratio(), 0.5, 1e-9);
    return true;
}

TEST_CASE(Ellipse_FullAndPartialBounds) {
    CadDatabase db;

    // Full ellipse: center (10,10), major (4,0), ratio 0.5 -> box 6..14 / 8..12
    uint64_t id = db.add_ellipse({10.0, 10.0}, {4.0, 0.0}, 0.5);
    ASSERT_TRUE(id != 0);
    Bounds2D b = db.get_entity(id)->bounds(nullptr);
    ASSERT_NEAR(b.min_pt.x, 6.0, 1e-9);
    ASSERT_NEAR(b.min_pt.y, 8.0, 1e-9);
    ASSERT_NEAR(b.max_pt.x, 14.0, 1e-9);
    ASSERT_NEAR(b.max_pt.y, 12.0, 1e-9);

    // Rotated major axis (0,4): major extent along Y (box 8..12 / 6..14)
    id = db.add_ellipse({10.0, 10.0}, {0.0, 4.0}, 0.5);
    b = db.get_entity(id)->bounds(nullptr);
    ASSERT_NEAR(b.min_pt.x, 8.0, 1e-9);
    ASSERT_NEAR(b.min_pt.y, 6.0, 1e-9);
    ASSERT_NEAR(b.max_pt.x, 12.0, 1e-9);
    ASSERT_NEAR(b.max_pt.y, 14.0, 1e-9);

    // Partial ellipse (quarter from 0 to 90 deg): true tight box is 10..14 / 10..12
    id = db.add_ellipse({10.0, 10.0}, {4.0, 0.0}, 0.5, 0.0, Geometry::deg_to_rad(90.0));
    b = db.get_entity(id)->bounds(nullptr);
    ASSERT_NEAR(b.min_pt.x, 10.0, 1e-9);
    ASSERT_NEAR(b.min_pt.y, 10.0, 1e-9);
    ASSERT_NEAR(b.max_pt.x, 14.0, 1e-9);
    ASSERT_NEAR(b.max_pt.y, 12.0, 1e-9);

    // Validation: ratio out of (0, 1], zero major axis
    ASSERT_EQ(db.add_ellipse({0.0, 0.0}, {4.0, 0.0}, 1.5), 0UL);
    ASSERT_TRUE(db.last_error() == KernelError::DegenerateEllipse);
    ASSERT_EQ(db.add_ellipse({0.0, 0.0}, {4.0, 0.0}, 0.0), 0UL);
    ASSERT_TRUE(db.last_error() == KernelError::DegenerateEllipse);
    ASSERT_EQ(db.add_ellipse({0.0, 0.0}, {0.0, 0.0}, 0.5), 0UL);
    ASSERT_TRUE(db.last_error() == KernelError::DegenerateEllipse);
    return true;
}

TEST_CASE(Block_MirrorArcDirection) {
    CadDatabase db;
    CadBlock blk;
    blk.name = "ARCBLK";
    CadEntity arc;
    arc.become(EntityType::Arc);
    arc.center_pt() = {1.0, 0.0};
    arc.radius() = 1.0;
    arc.start_angle() = 0.0;                        // quarter arc CCW
    arc.end_angle() = Geometry::deg_to_rad(90.0);
    blk.entities.push_back(arc);
    ASSERT_TRUE(db.add_block(std::move(blk)));

    // Mirror scale (-1, 1) at (10, 0): uniform mirror keeps an Arc with a
    // REVERSED sweep (RFC v3.0 transform_entity).
    const uint64_t id = db.add_insert("ARCBLK", {10.0, 0.0}, {-1.0, 1.0}, 0.0);
    const auto parts = db.explode_insert(*db.get_entity(id));
    ASSERT_EQ(parts.size(), std::size_t{1});
    ASSERT_TRUE(parts[0].type() == EntityType::Arc);
    ASSERT_TRUE(parts[0].center_pt().nearly_equals(Point2D{9.0, 0.0}));
    // Mirrored start/end points: (2,0)->(8,0) and (1,1)->(9,1)
    const Point2D ps{9.0 + std::cos(parts[0].start_angle()), 0.0 + std::sin(parts[0].start_angle())};
    const Point2D pe{9.0 + std::cos(parts[0].end_angle()), 0.0 + std::sin(parts[0].end_angle())};
    ASSERT_TRUE(ps.nearly_equals(Point2D{8.0, 0.0}) || ps.nearly_equals(Point2D{9.0, 1.0}));
    ASSERT_TRUE(pe.nearly_equals(Point2D{8.0, 0.0}) || pe.nearly_equals(Point2D{9.0, 1.0}));
    return true;
}

namespace {

constexpr double kRot30 = 30.0 * PI / 180.0;
constexpr double kQuarter = PI * 0.5;

enum class Shape { Circle, Arc, Ellipse, EllipseArc };

bool is_directed(Shape shape) {
    return shape == Shape::Arc || shape == Shape::EllipseArc;
}

CadEntity make_src(Shape shape) {
    CadEntity ent;
    if (shape == Shape::Circle) {
        ent.become(EntityType::Circle);
        ent.center_pt() = {0.0, 0.0};
        ent.radius() = 1.0;
    } else if (shape == Shape::Arc) {
        ent.become(EntityType::Arc);
        ent.center_pt() = {0.0, 0.0};
        ent.radius() = 1.0;
        ent.start_angle() = 0.0;
        ent.end_angle() = kQuarter;
    } else {
        ent.become(EntityType::Ellipse);
        ent.center_pt() = {0.0, 0.0};
        ent.major_axis() = {2.0, 0.0};
        ent.axis_ratio() = 0.5;
        ent.start_angle() = 0.0;
        ent.end_angle() = (shape == Shape::EllipseArc) ? kQuarter : 0.0;
    }
    return ent;
}

Point2D src_point(Shape shape, double t) {
    if (shape == Shape::Ellipse || shape == Shape::EllipseArc) {
        return {2.0 * std::cos(t), 1.0 * std::sin(t)};
    }
    return {std::cos(t), std::sin(t)};
}

Point2D ellipse_at(const CadEntity& e, double t) {
    const Point2D minor{-e.major_axis().y * e.axis_ratio(), e.major_axis().x * e.axis_ratio()};
    return e.center_pt() + e.major_axis() * std::cos(t) + minor * std::sin(t);
}

// Radial gap is zero exactly when p is on the ellipse. Relative to |p|.
bool on_ellipse(const CadEntity& e, const Point2D& p) {
    const Point2D A = e.major_axis();
    const double a = A.length();
    const Point2D B{-A.y * e.axis_ratio(), A.x * e.axis_ratio()};
    const double b = B.length();
    const double mag = std::max(1.0, std::hypot(p.x, p.y));
    if (!(a > 0.0) || !(b > 0.0)) {
        return p.distance_to(e.center_pt()) <= 1e-9 * mag;
    }
    const Point2D u = A / a;
    const Point2D d = p - e.center_pt();
    const double x = d.dot(u);
    const double y = d.dot(Point2D{-u.y, u.x});
    const double n = std::hypot(x / a, y / b);
    if (!(n > 0.0)) {
        return std::min(a, b) <= 1e-9 * mag;
    }
    const Point2D q = e.center_pt() + A * ((x / a) / n) + B * ((y / b) / n);
    return p.distance_to(q) <= 1e-9 * mag;
}

bool near_rel(const Point2D& a, const Point2D& b) {
    const double mag = std::max(1.0, std::max(std::hypot(a.x, a.y), std::hypot(b.x, b.y)));
    return a.distance_to(b) <= 1e-9 * mag;
}

bool image_lies_on_ellipse(const char* label, Shape shape, bool scale_then_rot,
                           double sx, double sy, const Point2D& origin, const Transform2D& M) {
    CadDatabase db;
    CadBlock src;
    src.name = "SRC";
    src.entities.push_back(make_src(shape));
    if (!db.add_block(std::move(src))) {
        std::cerr << "  " << label << ": add_block SRC failed\n";
        return false;
    }
    const char* top = "SRC";
    double rot = kRot30;
    if (scale_then_rot) {
        CadBlock wrap;
        wrap.name = "WRAP";
        CadEntity ins;
        ins.become(EntityType::Insert);
        ins.block_name() = "SRC";
        ins.insert_pt() = {0.0, 0.0};
        ins.scale() = {1.0, 1.0};
        ins.rotation_rad() = kRot30;
        wrap.entities.push_back(ins);
        if (!db.add_block(std::move(wrap))) {
            std::cerr << "  " << label << ": add_block WRAP failed\n";
            return false;
        }
        top = "WRAP";
        rot = 0.0;
    }
    const uint64_t id = db.add_insert(top, origin, Point2D{sx, sy}, rot);
    const CadEntity* inserted = (id == 0) ? nullptr : db.get_entity(id);
    if (inserted == nullptr) {
        std::cerr << "  " << label << ": add_insert failed\n";
        return false;
    }
    const auto parts = db.explode_insert(*inserted);
    if (parts.size() != std::size_t{1} || parts[0].type() != EntityType::Ellipse) {
        std::cerr << "  " << label << ": explode did not yield one ellipse\n";
        return false;
    }
    const CadEntity& out = parts[0];
    const double t1 = is_directed(shape) ? kQuarter : TWO_PI;
    const int n = is_directed(shape) ? 9 : 17;
    for (int i = 0; i < n; ++i) {
        const double u = static_cast<double>(i) / static_cast<double>(n - 1);
        const Point2D image = M.transform(src_point(shape, t1 * u));
        if (!on_ellipse(out, image)) {
            std::cerr << "  " << label << ": image point off the ellipse\n";
            return false;
        }
    }
    if (!is_directed(shape)) {
        return true;
    }
    double span = Geometry::normalize_angle(out.end_angle()) - Geometry::normalize_angle(out.start_angle());
    if (span < 0.0) {
        span += TWO_PI;
    }
    const Point2D got_s = ellipse_at(out, out.start_angle());
    const Point2D got_e = ellipse_at(out, out.end_angle());
    const Point2D got_m = ellipse_at(out, out.start_angle() + 0.5 * span);
    const Point2D img_s = M.transform(src_point(shape, 0.0));
    const Point2D img_e = M.transform(src_point(shape, kQuarter));
    const Point2D img_m = M.transform(src_point(shape, 0.5 * kQuarter));
    const bool mirrored = M.determinant() < 0.0;
    const bool ends_ok = mirrored
        ? (near_rel(got_s, img_e) && near_rel(got_e, img_s))
        : (near_rel(got_s, img_s) && near_rel(got_e, img_e));
    if (!ends_ok || !near_rel(got_m, img_m)) {
        std::cerr << "  " << label << ": arc direction or endpoints\n";
        return false;
    }
    return true;
}

bool check_maps(Shape shape, const char* shape_name) {
    struct Row {
        const char* name;
        bool scale_then_rot;
        double sx;
        double sy;
    };
    const Row rows[3] = {
        {"R30*S(3,1)", false, 3.0, 1.0},
        {"S(3,1)*R30", true, 3.0, 1.0},
        {"R30*S(-3,1)", false, -3.0, 1.0},
    };
    const Point2D origins[2] = {Point2D{0.0, 0.0}, Point2D{9.9e7, 9.9e7}};
    for (const Point2D& origin : origins) {
        for (const Row& row : rows) {
            const Transform2D spin = row.scale_then_rot
                ? Transform2D::scaling(row.sx, row.sy) * Transform2D::rotation(kRot30)
                : Transform2D::rotation(kRot30) * Transform2D::scaling(row.sx, row.sy);
            const Transform2D M = Transform2D::translation(origin) * spin;
            std::string label = shape_name;
            label.append(" ");
            label.append(row.name);
            if (!image_lies_on_ellipse(label.c_str(), shape, row.scale_then_rot,
                                       row.sx, row.sy, origin, M)) {
                return false;
            }
        }
    }
    return true;
}

}  // namespace

TEST_CASE(Block_CircleRotatedNonUniformLiesOnEllipse) {
    // Circle r=1 under R(30)*S(3,1), S(3,1)*R(30), and mirrored R(30)*S(-3,1),
    // at the origin and at insert (9.9e7, 9.9e7). Every image sample lies on
    // the exploded ellipse within 1e-9 relative to max(1, |point|).
    ASSERT_TRUE(check_maps(Shape::Circle, "circle"));
    return true;
}

TEST_CASE(Block_ArcRotatedNonUniformDirection) {
    // Quarter arc. Positive determinant keeps source order. The mirrored
    // map (det < 0) reverses it: start is the image of the source end,
    // end is the image of the source start, and the swept midpoint is the
    // image of the source midpoint.
    ASSERT_TRUE(check_maps(Shape::Arc, "arc"));
    return true;
}

TEST_CASE(Block_EllipseRotatedNonUniformLiesOnEllipse) {
    // Full ellipse (major (2,0), ratio 0.5) and the same ellipse as a
    // quarter. The quarter uses the ellipse parameter branch, including
    // the mirrored reversal of start and end.
    ASSERT_TRUE(check_maps(Shape::Ellipse, "ellipse"));
    ASSERT_TRUE(check_maps(Shape::EllipseArc, "ellipse-arc"));
    return true;
}

// The arrow runs (0,0)-(4,0) with a tip at (4,2). The insert at (2,3)
// moves every point by that amount.
TEST_CASE(Block_ALeaderMovesWithTheInsert) {
    CadDatabase db;
    CadBlock blk;
    blk.name = "MARK";
    CadEntity led;
    led.become(EntityType::Leader);
    led.points() = {{0.0, 0.0}, {4.0, 0.0}};
    led.leader_tips() = {{4.0, 2.0}};
    led.text_height() = 0.60;
    led.arrow_size() = 0.20;
    blk.entities.push_back(led);
    ASSERT_TRUE(db.add_block(std::move(blk)));
    const uint64_t id = db.add_insert("MARK", {2.0, 3.0});
    ASSERT_TRUE(id > 0);
    const auto parts = db.explode_insert(*db.get_entity(id));
    ASSERT_EQ(parts.size(), std::size_t{1});
    ASSERT_EQ(parts[0].type(), EntityType::Leader);
    ASSERT_EQ(parts[0].points().size(), std::size_t{2});
    ASSERT_NEAR(parts[0].points()[0].x, 2.0, 1e-12);
    ASSERT_NEAR(parts[0].points()[0].y, 3.0, 1e-12);
    ASSERT_NEAR(parts[0].points()[1].x, 6.0, 1e-12);
    ASSERT_NEAR(parts[0].points()[1].y, 3.0, 1e-12);
    ASSERT_EQ(parts[0].leader_tips().size(), std::size_t{1});
    ASSERT_NEAR(parts[0].leader_tips()[0].x, 6.0, 1e-12);
    ASSERT_NEAR(parts[0].leader_tips()[0].y, 5.0, 1e-12);
    return true;
}

