// NSCAD 2D CAD Kernel - Math Migration Annotation Tests
#include "test_framework.h"
#include "nscad/database.hpp"
#include "nscad/dimensions.hpp"
#include "nscad/entities.hpp"
#include "nscad/geometry.hpp"
#include "nscad/hatch.hpp"
#include "nscad/leader.hpp"
#include "nscad/mtext.hpp"

#include <bit>
#include <cmath>
#include <cstdint>

namespace {

using namespace nscad::kernel;

std::uint64_t bits_of(double v) {
    return std::bit_cast<std::uint64_t>(v);
}

} // namespace

TEST_CASE(MathMigrationAnnotation_HatchFrozenBits) {
    PolygonWithHoles pwh;
    pwh.outer.vertices = {
        {12345678.0, 87654321.0},
        {12345688.0, 87654321.0},
        {12345688.0, 87654331.0},
        {12345678.0, 87654331.0},
    };

    HatchKernel hk45;
    hk45.pattern_id = "ANSI31";
    hk45.flags = HATCH_NONE;
    hk45.scale = 1.0;
    hk45.angle_rad = Geometry::deg_to_rad(45.0);
    hk45.boundary_loops.push_back(pwh);
    const HatchResult r45 = compute_hatch_fill(hk45);
    ASSERT_EQ(r45.error, KernelError::None);
    ASSERT_EQ(r45.segments.size(), std::size_t{3});
    ASSERT_EQ(bits_of(r45.segments.front().p1.x), UINT64_C(0x41678c2abc000003));
    ASSERT_EQ(bits_of(r45.segments.front().p1.y), UINT64_C(0x4194e5fec4000000));
    ASSERT_EQ(bits_of(r45.segments.front().p2.x), UINT64_C(0x41678c2abc000003));
    ASSERT_EQ(bits_of(r45.segments.front().p2.y), UINT64_C(0x4194e5feec000000));
    ASSERT_EQ(bits_of(r45.segments.back().p1.x), UINT64_C(0x41678c29f0cccccf));
    ASSERT_EQ(bits_of(r45.segments.back().p1.y), UINT64_C(0x4194e5fec4000000));
    ASSERT_EQ(bits_of(r45.segments.back().p2.x), UINT64_C(0x41678c29f0cccccf));
    ASSERT_EQ(bits_of(r45.segments.back().p2.y), UINT64_C(0x4194e5feec000000));

    HatchKernel hk30 = hk45;
    hk30.angle_rad = Geometry::deg_to_rad(30.0);
    const HatchResult r30 = compute_hatch_fill(hk30);
    ASSERT_EQ(r30.error, KernelError::None);
    ASSERT_EQ(r30.segments.size(), std::size_t{4});
    ASSERT_EQ(bits_of(r30.segments.front().p1.x), UINT64_C(0x41678c2ae8e740a5));
    ASSERT_EQ(bits_of(r30.segments.front().p1.y), UINT64_C(0x4194e5fec4000000));
    ASSERT_EQ(bits_of(r30.segments.front().p2.x), UINT64_C(0x41678c2b00000001));
    ASSERT_EQ(bits_of(r30.segments.front().p2.y), UINT64_C(0x4194e5fecec65592));
    ASSERT_EQ(bits_of(r30.segments.back().p1.x), UINT64_C(0x41678c29bfffffff));
    ASSERT_EQ(bits_of(r30.segments.back().p1.y), UINT64_C(0x4194e5feccb32689));
    ASSERT_EQ(bits_of(r30.segments.back().p2.x), UINT64_C(0x41678c2a03184ad7));
    ASSERT_EQ(bits_of(r30.segments.back().p2.y), UINT64_C(0x4194e5feec000000));
    return true;
}

TEST_CASE(MathMigrationAnnotation_DimensionFrozenBits) {
    const Point2D apex{12345678.5, 87654321.25};
    const double a1 = Geometry::deg_to_rad(30.0);
    const double a2 = Geometry::deg_to_rad(135.0);
    const Point2D p1{apex.x + 20.0 * std::cos(a1), apex.y + 20.0 * std::sin(a1)};
    const Point2D p2{apex.x + 20.0 * std::cos(a2), apex.y + 20.0 * std::sin(a2)};
    const DimensionGeometry ang = Dimension::calculate_angular(apex, p1, p2, 10.0);
    ASSERT_EQ(ang.error, KernelError::None);
    ASSERT_EQ(bits_of(ang.dim_line_start.x), UINT64_C(0x41678c2ae520cd13));
    ASSERT_EQ(bits_of(ang.dim_line_start.y), UINT64_C(0x4194e5fed9000000));
    ASSERT_EQ(bits_of(ang.dim_line_end.x), UINT64_C(0x41678c28edb9cfff));
    ASSERT_EQ(bits_of(ang.dim_line_end.y), UINT64_C(0x4194e5fee148c600));
    ASSERT_EQ(bits_of(ang.text_position.x), UINT64_C(0x41678c29fa6518a4));
    ASSERT_EQ(bits_of(ang.text_position.y), UINT64_C(0x4194e5feed40ae6a));
    ASSERT_EQ(bits_of(ang.text_rotation), UINT64_C(0x0000000000000000));

    const DimensionGeometry aligned = Dimension::calculate(
        Point2D{100.0, 200.0}, Point2D{110.0, 210.0}, 5.0);
    ASSERT_EQ(aligned.error, KernelError::None);
    ASSERT_EQ(bits_of(aligned.text_rotation), UINT64_C(0x3fe921fb54442d18));
    return true;
}

TEST_CASE(MathMigrationAnnotation_BlockMTextLeaderFrozenBits) {
    CadDatabase db;
    CadBlock blk;
    blk.name = "ARC_BLK";
    blk.base_point = {0.0, 0.0};
    CadEntity arc;
    arc.become(EntityType::Arc);
    arc.center_pt() = {10.0, 5.0};
    arc.radius() = 8.0;
    arc.start_angle() = Geometry::deg_to_rad(20.0);
    arc.end_angle() = Geometry::deg_to_rad(110.0);
    blk.entities.push_back(arc);
    ASSERT_TRUE(db.add_block(std::move(blk)));
    const uint64_t ins_id = db.add_insert("ARC_BLK", {100.0, 200.0}, {2.0, 3.0},
                                          Geometry::deg_to_rad(45.0));
    ASSERT_TRUE(ins_id != 0);
    const auto exploded = db.explode_insert(*db.get_entity(ins_id));
    ASSERT_EQ(exploded.size(), std::size_t{1});
    ASSERT_EQ(bits_of(exploded[0].center_pt().x), UINT64_C(0x4059e2463000f856));
    ASSERT_EQ(bits_of(exploded[0].center_pt().y), UINT64_C(0x406c17f5a803652d));
    ASSERT_EQ(bits_of(exploded[0].start_angle()), UINT64_C(0x40143eee03e1961a));
    ASSERT_EQ(bits_of(exploded[0].end_angle()), UINT64_C(0x3fd657184ae74486));

    CadEntity mt;
    mt.become(EntityType::MText);
    mt.insert_pt() = {100.0, 200.0};
    mt.text_value() = "HELLO\nWORLD";
    mt.text_height() = 2.0;
    mt.mtext_width() = 0.0;
    mt.rotation_rad() = Geometry::deg_to_rad(45.0);
    mt.text_halign() = TextHAlign::Left;
    mt.text_valign() = TextVAlign::Top;
    const Bounds2D mb = mt.bounds();
    ASSERT_EQ(bits_of(mb.min_pt.x), UINT64_C(0x4059000000000000));
    ASSERT_EQ(bits_of(mb.min_pt.y), UINT64_C(0x4068a57d86660311));
    ASSERT_EQ(bits_of(mb.max_pt.x), UINT64_C(0x405ac48c6001f0ac));
    ASSERT_EQ(bits_of(mb.max_pt.y), UINT64_C(0x406987c3b666fb67));

    CadEntity led;
    led.become(EntityType::Leader);
    led.points() = {{0.0, 0.0}, {10.0, 0.0}, {20.0, 10.0}};
    led.text_value() = "NOTE";
    led.arrow_size() = 0.2;
    led.text_height() = 1.0;
    const auto lparts = Leader::explode(led);
    const CadEntity* note = nullptr;
    for (const auto& part : lparts) {
        if (part.type() == EntityType::Text) {
            note = &part;
            break;
        }
    }
    ASSERT_TRUE(note != nullptr);
    ASSERT_EQ(bits_of(note->rotation_rad()), UINT64_C(0x3fe921fb54442d18));
    return true;
}

TEST_CASE(MathMigrationAnnotation_RangeGuard) {
    const double big = 1.0e7;
    const double red = std::fmod(big, TWO_PI);

    // BlockMath.cpp guard (non-uniform scale Arc -> Ellipse)
    CadDatabase db;
    auto make_arc_block = [&](const std::string& name, double start_ang) {
        CadBlock blk;
        blk.name = name;
        blk.base_point = {0.0, 0.0};
        CadEntity arc;
        arc.become(EntityType::Arc);
        arc.center_pt() = {10.0, 5.0};
        arc.radius() = 8.0;
        arc.start_angle() = start_ang;
        arc.end_angle() = 1.0;
        blk.entities.push_back(arc);
        return db.add_block(std::move(blk));
    };
    ASSERT_TRUE(make_arc_block("G_BIG", big));
    ASSERT_TRUE(make_arc_block("G_RED", red));
    const uint64_t id_big = db.add_insert("G_BIG", {100.0, 200.0}, {2.0, 3.0}, 0.5);
    const uint64_t id_red = db.add_insert("G_RED", {100.0, 200.0}, {2.0, 3.0}, 0.5);
    const auto exp_big = db.explode_insert(*db.get_entity(id_big));
    const auto exp_red = db.explode_insert(*db.get_entity(id_red));
    ASSERT_EQ(exp_big.size(), std::size_t{1});
    ASSERT_EQ(exp_red.size(), std::size_t{1});
    ASSERT_TRUE(std::isfinite(exp_big[0].start_angle()));
    ASSERT_TRUE(std::isfinite(exp_big[0].end_angle()));
    ASSERT_TRUE(bits_of(exp_big[0].start_angle()) != bits_of(exp_red[0].start_angle()));
    ASSERT_EQ(bits_of(exp_big[0].end_angle()), bits_of(exp_red[0].end_angle()));

    // MText.cpp guard
    CadEntity mt_big;
    mt_big.become(EntityType::MText);
    mt_big.insert_pt() = {100.0, 200.0};
    mt_big.text_value() = "HELLO\nWORLD";
    mt_big.text_height() = 2.0;
    mt_big.mtext_width() = 0.0;
    mt_big.rotation_rad() = big;
    mt_big.text_halign() = TextHAlign::Center;
    mt_big.text_valign() = TextVAlign::Middle;

    CadEntity mt_red = mt_big;
    mt_red.rotation_rad() = red;

    const auto mexp_big = MText::explode(mt_big);
    const auto mexp_red = MText::explode(mt_red);
    ASSERT_EQ(mexp_big.size(), mexp_red.size());
    const double cos_1e7 = std::bit_cast<double>(UINT64_C(0xbfed085be7a8f4a1));
    const double sin_1e7 = std::bit_cast<double>(UINT64_C(0x3fdaea414a8a3352));
    for (std::size_t i = 0; i < mexp_big.size(); ++i) {
        ASSERT_TRUE(std::isfinite(mexp_big[i].insert_pt().x));
        ASSERT_TRUE(std::isfinite(mexp_big[i].insert_pt().y));
    }
    ASSERT_NEAR(mexp_big[0].insert_pt().x, 100.0 + 3.0 * cos_1e7, 1e-12);
    ASSERT_NEAR(mexp_big[0].insert_pt().y, 200.0 + 3.0 * sin_1e7, 1e-12);
    return true;
}
