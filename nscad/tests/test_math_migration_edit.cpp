// NSCAD 2D CAD Kernel - Math Migration Edit, Selection & Snap Tests
#include "test_framework.h"
#include "nscad/database.hpp"
#include "nscad/entities.hpp"
#include "nscad/geometry.hpp"
#include "nscad/grip.hpp"
#include "nscad/snap_engine.hpp"
#include "nscad/transform2d.hpp"

#include <bit>
#include <cmath>
#include <cstdint>

namespace {

using namespace nscad::kernel;

std::uint64_t bits_of(double v) {
    return std::bit_cast<std::uint64_t>(v);
}

} // namespace

TEST_CASE(MathMigrationEdit_EditTrimFrozenBits) {
    {
        CadDatabase db;
        CadEntity pl;
        pl.become(EntityType::Polyline);
        pl.points() = {{41234567.0, 4567890.0}, {41234587.0, 4567890.0}};
        pl.bulges() = {0.5, 0.0};
        const uint64_t pl_id = db.add_entity(pl);
        CadEntity cutter;
        cutter.become(EntityType::Line);
        cutter.start_pt() = {41234577.0, 4567880.0};
        cutter.end_pt() = {41234577.0, 4567900.0};
        const uint64_t cut_id = db.add_entity(cutter);
        ASSERT_TRUE(db.trim_entity(pl_id, {cut_id}, {41234585.0, 4567887.9}));
        const CadEntity* res = db.get_entity(pl_id);
        ASSERT_TRUE(res != nullptr);
        ASSERT_EQ(res->points().size(), std::size_t{2});
        ASSERT_EQ(bits_of(res->points()[1].x), UINT64_C(0x4183a98488000000));
        ASSERT_EQ(bits_of(res->points()[1].y), UINT64_C(0x41516cd340000000));
        ASSERT_EQ(bits_of(res->bulges()[0]), UINT64_C(0x3fce3779b97f4a7e));
    }
    {
        CadDatabase db;
        CadEntity arc;
        arc.become(EntityType::Arc);
        arc.center_pt() = {41234567.0, 4567890.0};
        arc.radius() = 15.0;
        arc.start_angle() = Geometry::deg_to_rad(30.0);
        arc.end_angle() = Geometry::deg_to_rad(137.0);
        const uint64_t arc_id = db.add_entity(arc);
        CadEntity cutter;
        cutter.become(EntityType::Line);
        cutter.start_pt() = {41234567.0, 4567890.0};
        cutter.end_pt() = {41234587.0, 4567910.0};
        const uint64_t cut_id = db.add_entity(cutter);
        ASSERT_TRUE(db.trim_entity(arc_id, {cut_id}, {41234567.0 + 13.0, 4567890.0 + 7.5}));
        const CadEntity* res = db.get_entity(arc_id);
        ASSERT_TRUE(res != nullptr);
        ASSERT_EQ(bits_of(res->start_angle()), UINT64_C(0x3fe921fb54564730));
        ASSERT_EQ(bits_of(res->end_angle()), UINT64_C(0x400320f999bc6c47));
    }
    return true;
}

TEST_CASE(MathMigrationEdit_EditFilletFrozenBits) {
    CadDatabase db;
    CadEntity la;
    la.become(EntityType::Line);
    la.start_pt() = {41234567.0, 4567890.0};
    la.end_pt() = {41234567.0 + 50.0, 4567890.0};
    const uint64_t id_a = db.add_entity(la);

    CadEntity lb;
    lb.become(EntityType::Line);
    lb.start_pt() = {41234567.0, 4567890.0};
    const double a137 = Geometry::deg_to_rad(137.0);
    lb.end_pt() = {41234567.0 + 50.0 * std::cos(a137), 4567890.0 + 50.0 * std::sin(a137)};
    const uint64_t id_b = db.add_entity(lb);

    const uint64_t arc_id = db.fillet_lines(id_a, id_b, 8.0);
    ASSERT_TRUE(arc_id != 0);
    const CadEntity* farc = db.get_entity(arc_id);
    const CadEntity* fb = db.get_entity(id_b);
    ASSERT_TRUE(farc != nullptr);
    ASSERT_TRUE(fb != nullptr);
    ASSERT_EQ(bits_of(farc->center_pt().x), UINT64_C(0x4183a9845135d449));
    ASSERT_EQ(bits_of(farc->center_pt().y), UINT64_C(0x41516cd680000000));
    ASSERT_EQ(bits_of(farc->start_angle()), UINT64_C(0xc00291ff64bda530));
    ASSERT_EQ(bits_of(farc->end_angle()), UINT64_C(0xbff921fb54442d18));
    ASSERT_EQ(bits_of(fb->start_pt().x), UINT64_C(0x4183a984258ff7d5));
    ASSERT_EQ(bits_of(fb->start_pt().y), UINT64_C(0x41516cd5098c01f3));
    return true;
}

TEST_CASE(MathMigrationEdit_GripFrozenBits) {
    CadDatabase db;
    CadEntity arc;
    arc.become(EntityType::Arc);
    arc.center_pt() = {41234567.0, 4567890.0};
    arc.radius() = 12.5;
    arc.start_angle() = Geometry::deg_to_rad(30.0);
    arc.end_angle() = Geometry::deg_to_rad(137.0);
    const uint64_t arc_id = db.add_entity(arc);
    const auto grips = grip_points(*db.get_entity(arc_id));
    ASSERT_EQ(grips.size(), std::size_t{4});
    ASSERT_EQ(bits_of(grips[1].position.x), UINT64_C(0x4183a9848e9a4016));
    ASSERT_EQ(bits_of(grips[1].position.y), UINT64_C(0x41516cd610000000));
    ASSERT_EQ(bits_of(grips[2].position.x), UINT64_C(0x4183a98443520095));
    ASSERT_EQ(bits_of(grips[2].position.y), UINT64_C(0x41516cd79adb841b));
    ASSERT_EQ(bits_of(grips[3].position.x), UINT64_C(0x4183a983eedd5862));
    ASSERT_EQ(bits_of(grips[3].position.y), UINT64_C(0x41516cd6a199439f));

    const double a45 = Geometry::deg_to_rad(45.0);
    const Point2D new_pos{41234567.0 + 15.0 * std::cos(a45), 4567890.0 + 15.0 * std::sin(a45)};
    ASSERT_EQ(db.stretch_grip(arc_id, grips[1], new_pos), StretchResult::Ok);
    const CadEntity* stretched = db.get_entity(arc_id);
    ASSERT_TRUE(stretched != nullptr);
    ASSERT_EQ(bits_of(stretched->start_angle()), UINT64_C(0x3fe921fb54564730));
    ASSERT_EQ(bits_of(stretched->radius()), UINT64_C(0x402dfffffff00baa));
    return true;
}

TEST_CASE(MathMigrationEdit_SelectionFrozenBits) {
    CadDatabase db;
    CadBlock blk;
    blk.name = "SEL_BLK";
    blk.base_point = {0.0, 0.0};
    CadEntity ln;
    ln.become(EntityType::Line);
    ln.start_pt() = {0.0, 0.0};
    ln.end_pt() = {10.0, 0.0};
    blk.entities.push_back(ln);
    ASSERT_TRUE(db.add_block(std::move(blk)));
    const uint64_t ins_id = db.add_insert("SEL_BLK", {41234567.0, 4567890.0}, {2.0, 3.0},
                                          Geometry::deg_to_rad(30.0));
    ASSERT_TRUE(ins_id != 0);
    SelectionSet sel;
    sel.add(ins_id);
    ASSERT_TRUE(db.set_selection(std::move(sel)));
    const Transform2D xform =
        Transform2D::rotation(Geometry::deg_to_rad(45.0), {41234567.0, 4567890.0}) *
        Transform2D::scaling(1.5, 1.5);
    ASSERT_EQ(db.transform_selection(xform), std::size_t{1});
    const CadEntity* ins = db.get_entity(ins_id);
    ASSERT_TRUE(ins != nullptr);
    ASSERT_EQ(bits_of(ins->insert_pt().x), UINT64_C(0x4189d7fd97cd155e));
    ASSERT_EQ(bits_of(ins->insert_pt().y), UINT64_C(0x4173ccb9ff848432));
    ASSERT_EQ(bits_of(ins->rotation_rad()), UINT64_C(0x3ff4f1a6c638d03e));
    ASSERT_EQ(bits_of(ins->scale().x), UINT64_C(0x4008000000000001));
    ASSERT_EQ(bits_of(ins->scale().y), UINT64_C(0x4012000000000000));
    return true;
}

TEST_CASE(MathMigrationEdit_SnapFrozenBits) {
    const Point2D base{41234567.0, 4567890.0};
    const Point2D pol = snap_polar(base, {41234567.0 + 20.0, 4567890.0 + 13.0}, Geometry::deg_to_rad(30.0));
    ASSERT_EQ(bits_of(pol.x), UINT64_C(0x4183a984dd436fe4));
    ASSERT_EQ(bits_of(pol.y), UINT64_C(0x41516cd77b51ae75));

    CadDatabase db;
    CadEntity arc;
    arc.become(EntityType::Arc);
    arc.center_pt() = base;
    arc.radius() = 10.0;
    arc.start_angle() = Geometry::deg_to_rad(30.0);
    arc.end_angle() = Geometry::deg_to_rad(137.0);
    const uint64_t arc_id = db.add_entity(arc);
    const CadEntity* stored = db.get_entity(arc_id);
    ASSERT_TRUE(stored != nullptr);

    const SnapResult tang = snap_tangent(
        {41234567.0 + 25.0, 4567890.0},
        {41234567.0 + 4.0, 4567890.0 + 9.2},
        *stored, 5.0);
    ASSERT_TRUE(tang.snapped);
    ASSERT_EQ(bits_of(tang.point.x), UINT64_C(0x4183a98458000000));
    ASSERT_EQ(bits_of(tang.point.y), UINT64_C(0x41516cd6ca91d723));

    SnapEngine eng(SNAP_ENDPOINT | SNAP_MIDPOINT, 5.0);
    const double mid_approx = Geometry::deg_to_rad(83.5);
    const SnapResult mid_res = eng.snap(
        {41234567.0 + 10.0 * std::cos(mid_approx), 4567890.0 + 10.0 * std::sin(mid_approx)},
        db);
    ASSERT_TRUE(mid_res.snapped);
    ASSERT_EQ(bits_of(mid_res.point.x), UINT64_C(0x4183a984410e66de));
    ASSERT_EQ(bits_of(mid_res.point.y), UINT64_C(0x41516cd6fbe2d016));
    return true;
}

TEST_CASE(MathMigrationEdit_RangeGuard) {
    const double big_s = 1.0e7;
    const double big_e = 1.0e7 + 1.0;
    const double red_s = std::fmod(big_s, TWO_PI);
    const double red_e = std::fmod(big_e, TWO_PI);

    CadEntity arc_big;
    arc_big.become(EntityType::Arc);
    arc_big.center_pt() = {100.0, 200.0};
    arc_big.radius() = 10.0;
    arc_big.start_angle() = big_s;
    arc_big.end_angle() = big_e;

    CadEntity arc_red = arc_big;
    arc_red.start_angle() = red_s;
    arc_red.end_angle() = red_e;

    // Grip.cpp guards: start_angle, end_angle, and mid_ang
    const auto g_big = grip_points(arc_big);
    const auto g_red = grip_points(arc_red);
    ASSERT_EQ(g_big.size(), std::size_t{4});
    ASSERT_EQ(g_red.size(), std::size_t{4});
    ASSERT_TRUE(std::isfinite(g_big[1].position.x) && std::isfinite(g_big[1].position.y));
    ASSERT_TRUE(std::isfinite(g_big[2].position.x) && std::isfinite(g_big[2].position.y));
    ASSERT_TRUE(std::isfinite(g_big[3].position.x) && std::isfinite(g_big[3].position.y));
    const double cos_1e7 = std::bit_cast<double>(UINT64_C(0xbfed085be7a8f4a1));
    const double sin_1e7 = std::bit_cast<double>(UINT64_C(0x3fdaea414a8a3352));
    const double cos_1e7p1 = std::bit_cast<double>(UINT64_C(0xbfeb02b20ff99943));
    const double sin_1e7p1 = std::bit_cast<double>(UINT64_C(0xbfe128b4404d1668));
    const double cos_mid = std::bit_cast<double>(UINT64_C(0xbfefee30d67f71df));
    const double sin_mid = std::bit_cast<double>(UINT64_C(0xbfb0df07f3299480));
    ASSERT_NEAR(g_big[1].position.x, 100.0 + 10.0 * cos_1e7, 1e-12);
    ASSERT_NEAR(g_big[1].position.y, 200.0 + 10.0 * sin_1e7, 1e-12);
    ASSERT_NEAR(g_big[3].position.x, 100.0 + 10.0 * cos_1e7p1, 1e-12);
    ASSERT_NEAR(g_big[3].position.y, 200.0 + 10.0 * sin_1e7p1, 1e-12);
    ASSERT_NEAR(g_big[2].position.x, 100.0 + 10.0 * cos_mid, 1e-12);
    ASSERT_NEAR(g_big[2].position.y, 200.0 + 10.0 * sin_mid, 1e-12);

    // SnapEngine.cpp guards: SNAP_ENDPOINT (start/end), SNAP_MIDPOINT (mid_ang), snap_tangent (point_on_circle)
    CadDatabase db_big;
    const uint64_t id_big = db_big.add_entity(arc_big);
    CadDatabase db_red;
    const uint64_t id_red = db_red.add_entity(arc_red);
    ASSERT_TRUE(id_big != 0 && id_red != 0);

    SnapEngine eng_ep(SNAP_ENDPOINT, 5.0);
    const SnapResult s_big = eng_ep.snap(g_red[1].position, db_big);
    const SnapResult s_red = eng_ep.snap(g_red[1].position, db_red);
    ASSERT_TRUE(s_big.snapped && s_red.snapped);
    ASSERT_TRUE(std::isfinite(s_big.point.x) && std::isfinite(s_big.point.y));
    ASSERT_NEAR(s_big.point.x, 100.0 + 10.0 * cos_1e7, 1e-9);
    ASSERT_NEAR(s_big.point.y, 200.0 + 10.0 * sin_1e7, 1e-9);

    const SnapResult e_big = eng_ep.snap(g_red[3].position, db_big);
    const SnapResult e_red = eng_ep.snap(g_red[3].position, db_red);
    ASSERT_TRUE(e_big.snapped && e_red.snapped);
    ASSERT_TRUE(std::isfinite(e_big.point.x) && std::isfinite(e_big.point.y));
    ASSERT_NEAR(e_big.point.x, 100.0 + 10.0 * cos_1e7p1, 1e-9);
    ASSERT_NEAR(e_big.point.y, 200.0 + 10.0 * sin_1e7p1, 1e-9);

    SnapEngine eng_mid(SNAP_MIDPOINT, 5.0);
    const SnapResult m_big = eng_mid.snap(g_red[2].position, db_big);
    ASSERT_TRUE(m_big.snapped);
    ASSERT_TRUE(std::isfinite(m_big.point.x) && std::isfinite(m_big.point.y));

    // snap_tangent: cursor outside arc sweep exercises point_on_circle on start_angle and end_angle
    const Point2D from_pt{120.0, 200.0};
    const Point2D off_arc_cursor{100.0, 190.0};
    const SnapResult t_big = snap_tangent(from_pt, off_arc_cursor, *db_big.get_entity(id_big), 25.0);
    const SnapResult t_red = snap_tangent(from_pt, off_arc_cursor, *db_red.get_entity(id_red), 25.0);
    ASSERT_EQ(t_big.snapped, t_red.snapped);
    return true;
}
