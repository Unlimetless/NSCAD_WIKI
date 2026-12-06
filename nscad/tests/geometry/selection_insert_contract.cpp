// Y2 insert composition, F23-1 sub-millimetre dimension text angle,
// and the svd_linear short-eigenvector case.
#include "test_framework.h"
#include "kernel.h"

#include <cmath>
#include <cstdint>
#include <cstring>
#include <iostream>

using namespace nscad::kernel;

namespace {

bool same_bits(double a, double b) {
    return Point2D{a, 0.0}.exact_equal(Point2D{b, 0.0});
}

double from_bits(std::uint64_t bits) {
    double v = 0.0;
    std::memcpy(&v, &bits, sizeof v);
    return v;
}

bool near_rel(const Point2D& a, const Point2D& b) {
    const double mag = std::max(1.0, std::max(std::hypot(a.x, a.y), std::hypot(b.x, b.y)));
    return a.distance_to(b) <= 1.0e-9 * mag;
}

bool add_seg_block(CadDatabase& db) {
    CadBlock blk;
    blk.name = "SEG";
    CadEntity line;
    line.become(EntityType::Line);
    line.start_pt() = {1.0, 0.0};
    line.end_pt() = {0.0, 1.0};
    blk.entities.push_back(line);
    return db.add_block(std::move(blk));
}

bool images_match(const char* label, double rot, const Point2D& scl,
                  const Transform2D& op, const Point2D& at) {
    CadDatabase db;
    if (!add_seg_block(db)) {
        std::cerr << "  " << label << ": add_block\n";
        return false;
    }
    const uint64_t id = db.add_insert("SEG", at, scl, rot);
    if (id == 0) {
        std::cerr << "  " << label << ": add_insert\n";
        return false;
    }
    SelectionSet sel;
    sel.add(id);
    if (!db.set_selection(sel)) {
        std::cerr << "  " << label << ": set_selection\n";
        return false;
    }
    if (db.transform_selection(op) != std::size_t{1}) {
        std::cerr << "  " << label << ": transform err=" << static_cast<int>(db.last_error()) << "\n";
        return false;
    }
    const CadEntity* ins = db.get_entity(id);
    if (ins == nullptr) {
        return false;
    }
    const Transform2D placed = Transform2D::translation(at) *
                               Transform2D::rotation(rot) *
                               Transform2D::scaling(scl.x, scl.y);
    const Transform2D world = op * placed;
    const auto parts = db.explode_insert(*ins);
    if (parts.size() != std::size_t{1} || parts[0].type() != EntityType::Line) {
        std::cerr << "  " << label << ": explode\n";
        return false;
    }
    if (!near_rel(parts[0].start_pt(), world.transform(Point2D{1.0, 0.0})) ||
        !near_rel(parts[0].end_pt(), world.transform(Point2D{0.0, 1.0}))) {
        std::cerr << "  " << label << ": image\n";
        return false;
    }
    return true;
}

bool shear_refused(const char* label, double rot, const Point2D& scl,
                   const Transform2D& op, const Point2D& at) {
    CadDatabase db;
    if (!add_seg_block(db)) {
        return false;
    }
    const uint64_t id = db.add_insert("SEG", at, scl, rot);
    const uint64_t line = db.add_line(at, Point2D{at.x + 1.0, at.y});
    if (id == 0 || line == 0) {
        std::cerr << "  " << label << ": add\n";
        return false;
    }
    SelectionSet sel;
    sel.add(id);
    sel.add(line);
    if (!db.set_selection(sel)) {
        return false;
    }
    const std::size_t n = db.transform_selection(op);
    if (n != std::size_t{0} || db.last_error() != KernelError::InsertShear) {
        std::cerr << "  " << label << ": n=" << n << " err=" << static_cast<int>(db.last_error()) << "\n";
        return false;
    }
    const CadEntity* ins = db.get_entity(id);
    const CadEntity* kept = db.get_entity(line);
    if (ins == nullptr || kept == nullptr) {
        return false;
    }
    if (!ins->insert_pt().exact_equal(at) || !ins->scale().exact_equal(scl) ||
        !same_bits(ins->rotation_rad(), rot)) {
        std::cerr << "  " << label << ": insert changed\n";
        return false;
    }
    if (!kept->start_pt().exact_equal(at) || !kept->end_pt().exact_equal(Point2D{at.x + 1.0, at.y})) {
        std::cerr << "  " << label << ": line changed\n";
        return false;
    }
    return true;
}

bool on_ellipse(const CadEntity& e, const Point2D& p) {
    if (e.type() != EntityType::Ellipse) {
        return false;
    }
    const Point2D A = e.major_axis();
    const double a = A.length();
    const Point2D B{-A.y * e.axis_ratio(), A.x * e.axis_ratio()};
    const double b = B.length();
    const double mag = std::max(1.0, std::hypot(p.x, p.y));
    if (!(a > 0.0) || !(b > 0.0)) {
        return false;
    }
    const Point2D u = A / a;
    const Point2D d = p - e.center_pt();
    const double x = d.dot(u);
    const double y = d.dot(Point2D{-u.y, u.x});
    const double n = std::hypot(x / a, y / b);
    if (!(n > 0.0)) {
        return false;
    }
    const Point2D q = e.center_pt() + A * ((x / a) / n) + B * ((y / b) / n);
    return p.distance_to(q) <= 1.0e-9 * mag;
}

bool nearly_uniform_ok(const char* label, const Point2D& at, double sx, double sy, double inner_rot) {
    CadDatabase db;
    CadBlock src;
    src.name = "SRC";
    CadEntity circ;
    circ.become(EntityType::Circle);
    circ.center_pt() = {0.0, 0.0};
    circ.radius() = 1.0;
    src.entities.push_back(circ);
    if (!db.add_block(std::move(src))) {
        return false;
    }
    CadBlock wrap;
    wrap.name = "WRAP";
    CadEntity ins;
    ins.become(EntityType::Insert);
    ins.block_name() = "SRC";
    ins.insert_pt() = {0.0, 0.0};
    ins.scale() = {1.0, 1.0};
    ins.rotation_rad() = inner_rot;
    wrap.entities.push_back(ins);
    if (!db.add_block(std::move(wrap))) {
        return false;
    }
    const uint64_t id = db.add_insert("WRAP", at, Point2D{sx, sy}, 0.0);
    if (id == 0) {
        std::cerr << "  " << label << ": insert\n";
        return false;
    }
    const auto parts = db.explode_insert(*db.get_entity(id));
    if (parts.size() != std::size_t{1} || parts[0].type() != EntityType::Ellipse) {
        std::cerr << "  " << label << ": not an ellipse\n";
        return false;
    }
    if (!(parts[0].major_axis().length() > 0.5)) {
        std::cerr << "  " << label << ": major axis collapsed\n";
        return false;
    }
    const Transform2D world = Transform2D::translation(at) *
                              Transform2D::scaling(sx, sy) *
                              Transform2D::rotation(inner_rot);
    for (int i = 0; i < 8; ++i) {
        const double t = PI * 0.25 * static_cast<double>(i);
        const Point2D image = world.transform(Point2D{std::cos(t), std::sin(t)});
        if (!on_ellipse(parts[0], image)) {
            std::cerr << "  " << label << ": sample off the ellipse\n";
            return false;
        }
    }
    return true;
}

} // namespace

TEST_CASE(Y2_Scale90Insert_StoresDecomposedAxes) {
    const Point2D origins[2] = {Point2D{0.0, 0.0}, Point2D{9.9e7, 9.9e7}};
    const double rots[2] = {PI * 0.5, -PI * 0.5};
    for (const Point2D& at : origins) {
        for (double rot : rots) {
            ASSERT_TRUE(images_match("S(2,1)*R90", rot, Point2D{1.0, 1.0},
                                     Transform2D::scaling(2.0, 1.0, at), at));
        }
    }
    return true;
}

TEST_CASE(Y2_MirrorOfRotatedInsert_MatchesMirrorTimesRotation) {
    const Point2D origins[2] = {Point2D{0.0, 0.0}, Point2D{9.9e7, 9.9e7}};
    const double rots[2] = {PI / 6.0, -PI / 6.0};
    for (const Point2D& at : origins) {
        for (double rot : rots) {
            ASSERT_TRUE(images_match("mirror_x", rot, Point2D{1.0, 1.0}, Transform2D::mirror_x(), at));
            ASSERT_TRUE(images_match("mirror_y", rot, Point2D{1.0, 1.0}, Transform2D::mirror_y(), at));
        }
    }
    return true;
}

TEST_CASE(Y2_RepresentableOps_KeepGeometry) {
    const Point2D origins[2] = {Point2D{0.0, 0.0}, Point2D{9.9e7, 9.9e7}};
    const double turns[2] = {PI / 6.0, -PI / 6.0};
    for (const Point2D& at : origins) {
        for (double turn : turns) {
            ASSERT_TRUE(images_match("rot*S(2,1)", 0.0, Point2D{2.0, 1.0},
                                     Transform2D::rotation(turn, at), at));
        }
        ASSERT_TRUE(images_match("mirror_x theta0", 0.0, Point2D{1.0, 1.0}, Transform2D::mirror_x(), at));
        ASSERT_TRUE(images_match("translate neg sx", 0.4, Point2D{-2.0, 3.0},
                                 Transform2D::translation(5.0, -1.0), at));
    }
    CadDatabase db;
    ASSERT_TRUE(add_seg_block(db));
    const uint64_t id = db.add_insert("SEG", Point2D{1.0, 2.0}, Point2D{-2.0, 3.0}, 0.4);
    ASSERT_TRUE(id != 0);
    SelectionSet sel;
    sel.add(id);
    ASSERT_TRUE(db.set_selection(sel));
    ASSERT_EQ(db.transform_selection(Transform2D::translation(5.0, -1.0)), std::size_t{1});
    const CadEntity* ins = db.get_entity(id);
    ASSERT_TRUE(ins != nullptr);
    ASSERT_TRUE(ins->scale().x < 0.0);
    ASSERT_TRUE(ins->scale().y > 0.0);
    ASSERT_NEAR(ins->rotation_rad(), 0.4, 1.0e-12);
    ASSERT_TRUE(ins->insert_pt().exact_equal(Point2D{6.0, 1.0}));

    const uint64_t mirrored = db.add_insert("SEG", Point2D{0.0, 0.0}, Point2D{1.0, 1.0}, 0.0);
    SelectionSet one;
    one.add(mirrored);
    ASSERT_TRUE(db.set_selection(one));
    ASSERT_EQ(db.transform_selection(Transform2D::mirror_x()), std::size_t{1});
    const CadEntity* flat = db.get_entity(mirrored);
    ASSERT_TRUE(flat != nullptr);
    ASSERT_TRUE(flat->scale().y < 0.0);
    ASSERT_NEAR(flat->rotation_rad(), 0.0, 1.0e-12);
    return true;
}

TEST_CASE(Y2_ShearOnInsert_RefusedUnchanged) {
    const Point2D origins[2] = {Point2D{0.0, 0.0}, Point2D{9.9e7, 9.9e7}};
    const double rots[2] = {PI / 6.0, -PI / 6.0};
    for (const Point2D& at : origins) {
        for (double rot : rots) {
            ASSERT_TRUE(shear_refused("S(3,1)", rot, Point2D{2.0, 1.0},
                                      Transform2D::scaling(3.0, 1.0, at), at));
            ASSERT_TRUE(shear_refused("S(1,3)", rot, Point2D{2.0, 1.0},
                                      Transform2D::scaling(1.0, 3.0, at), at));
        }
    }
    ASSERT_TRUE(shear_refused("shear_x", 0.0, Point2D{1.0, 1.0}, Transform2D::shear(0.5, 0.0), Point2D{0.0, 0.0}));
    ASSERT_TRUE(shear_refused("shear_y", 0.0, Point2D{1.0, 1.0}, Transform2D::shear(0.0, 0.5), Point2D{0.0, 0.0}));
    return true;
}

TEST_CASE(FIXT5_TransformSelection_SubMillimetreDimension_UpdatesTextAngle) {
    const Point2D origins[2] = {Point2D{0.0, 0.0}, Point2D{9.9e7, 9.9e7}};
    const double turns[2] = {PI * 0.25, -PI * 0.25};
    const double spans[2] = {5.0e-4, 2.0e-6};
    for (const Point2D& at : origins) {
        for (double turn : turns) {
            for (double span : spans) {
                CadDatabase db;
                const uint64_t id = Dimension::measure_segment(
                    db, at, Point2D{at.x + span, at.y}, 1.0e-3);
                ASSERT_TRUE(id != 0);
                SelectionSet sel;
                sel.add(id);
                ASSERT_TRUE(db.set_selection(sel));
                ASSERT_EQ(db.transform_selection(Transform2D::rotation(turn, at)), std::size_t{1});
                const CadEntity* dim = db.get_entity(id);
                ASSERT_TRUE(dim != nullptr);
                const double dx = dim->origin2().x - dim->origin1().x;
                const double dy = dim->origin2().y - dim->origin1().y;
                double expect = std::atan2(dy, dx);
                if (expect > PI * 0.5 + policy::ANGLE_EPS) {
                    expect -= PI;
                }
                if (expect <= -PI * 0.5 + policy::ANGLE_EPS) {
                    expect += PI;
                }
                ASSERT_TRUE(std::abs(dim->rotation_rad()) > 0.1);
                ASSERT_NEAR(dim->rotation_rad(), expect, 1.0e-12);
            }
        }
    }
    return true;
}

TEST_CASE(Eigenstep_NearlyUniformTinyOffDiagonal_MajorAxisHolds) {
    const Point2D origins[2] = {Point2D{0.0, 0.0}, Point2D{9.9e7, 9.9e7}};
    const double angles[2] = {1.0e-6, -1.0e-6};
    const double delta = 2.0e-7;
    for (const Point2D& at : origins) {
        for (double ang : angles) {
            ASSERT_TRUE(nearly_uniform_ok("sy", at, 1.0, 1.0 + delta, ang));
            ASSERT_TRUE(nearly_uniform_ok("sx", at, 1.0 + delta, 1.0, ang));
        }
    }
    return true;
}

TEST_CASE(Eigenstep_UniformAndAxisAligned_BitsUnchanged) {
    CadDatabase db;
    CadBlock circ;
    circ.name = "CIRC";
    CadEntity c;
    c.become(EntityType::Circle);
    c.center_pt() = {0.0, 0.0};
    c.radius() = 1.0;
    circ.entities.push_back(c);
    ASSERT_TRUE(db.add_block(std::move(circ)));
    CadBlock ell;
    ell.name = "ELL";
    CadEntity e;
    e.become(EntityType::Ellipse);
    e.center_pt() = {0.0, 0.0};
    e.major_axis() = {2.0, 0.0};
    e.axis_ratio() = 0.5;
    ell.entities.push_back(e);
    ASSERT_TRUE(db.add_block(std::move(ell)));

    const uint64_t axis = db.add_insert("CIRC", Point2D{0.0, 0.0}, Point2D{2.0, 1.0}, 0.0);
    const auto axis_parts = db.explode_insert(*db.get_entity(axis));
    ASSERT_EQ(axis_parts.size(), std::size_t{1});
    ASSERT_TRUE(axis_parts[0].type() == EntityType::Ellipse);
    ASSERT_TRUE(axis_parts[0].major_axis().exact_equal(Point2D{2.0, 0.0}));
    ASSERT_TRUE(same_bits(axis_parts[0].axis_ratio(), 0.5));

    const uint64_t tall = db.add_insert("CIRC", Point2D{0.0, 0.0}, Point2D{0.5, 2.0}, 0.0);
    const auto tall_parts = db.explode_insert(*db.get_entity(tall));
    ASSERT_EQ(tall_parts.size(), std::size_t{1});
    ASSERT_TRUE(tall_parts[0].major_axis().exact_equal(Point2D{0.0, 2.0}));
    ASSERT_TRUE(same_bits(tall_parts[0].axis_ratio(), 0.25));

    const uint64_t uni = db.add_insert("CIRC", Point2D{0.0, 0.0}, Point2D{3.0, 3.0}, 0.0);
    const auto uni_parts = db.explode_insert(*db.get_entity(uni));
    ASSERT_EQ(uni_parts.size(), std::size_t{1});
    ASSERT_TRUE(uni_parts[0].type() == EntityType::Circle);
    ASSERT_TRUE(same_bits(uni_parts[0].radius(), 3.0));

    const uint64_t spun = db.add_insert("CIRC", Point2D{0.0, 0.0}, Point2D{2.0, 2.0}, PI / 6.0);
    const auto spun_parts = db.explode_insert(*db.get_entity(spun));
    ASSERT_EQ(spun_parts.size(), std::size_t{1});
    ASSERT_TRUE(spun_parts[0].type() == EntityType::Circle);
    ASSERT_TRUE(same_bits(spun_parts[0].radius(), 2.0));

    const Point2D far{9.9e7, 9.9e7};
    const uint64_t y1 = db.add_insert("CIRC", far, Point2D{3.0, 1.0}, PI / 6.0);
    const auto y1_parts = db.explode_insert(*db.get_entity(y1));
    ASSERT_EQ(y1_parts.size(), std::size_t{1});
    ASSERT_TRUE(y1_parts[0].major_axis().exact_equal(
        Point2D{from_bits(0x4004c8dc2e423980ull), from_bits(0x3ff7ffffffffffffull)}));
    ASSERT_TRUE(same_bits(y1_parts[0].axis_ratio(), from_bits(0x3fd5555555555555ull)));
    ASSERT_TRUE(y1_parts[0].center_pt().exact_equal(far));

    const uint64_t ell_axis = db.add_insert("ELL", Point2D{0.0, 0.0}, Point2D{2.0, 1.0}, 0.0);
    const auto ell_axis_parts = db.explode_insert(*db.get_entity(ell_axis));
    ASSERT_EQ(ell_axis_parts.size(), std::size_t{1});
    ASSERT_TRUE(ell_axis_parts[0].major_axis().exact_equal(Point2D{4.0, 0.0}));
    ASSERT_TRUE(same_bits(ell_axis_parts[0].axis_ratio(), 0.25));

    const uint64_t ell_uni = db.add_insert("ELL", Point2D{0.0, 0.0}, Point2D{2.0, 2.0}, PI / 6.0);
    const auto ell_uni_parts = db.explode_insert(*db.get_entity(ell_uni));
    ASSERT_EQ(ell_uni_parts.size(), std::size_t{1});
    ASSERT_TRUE(ell_uni_parts[0].major_axis().exact_equal(
        Point2D{from_bits(0x400bb67ae8584cabull), from_bits(0x3fffffffffffffffull)}));
    ASSERT_TRUE(same_bits(ell_uni_parts[0].axis_ratio(), 0.5));
    return true;
}
