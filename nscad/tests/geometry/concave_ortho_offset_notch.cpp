// Notch closure, tie and orientation contracts for closed offsets.
// Outward U at distance 2 closes the notch. The tie snaps shut. A wider
// gap stays open. Orientation, rotation and translation keep that square.
#include "test_framework.h"
#include "kernel.h"
#include "nscad/polygon_offset.hpp"
#include "nscad/precision.hpp"
#include "geometry/concave_ortho_shapes.h"

using namespace nscad::kernel;
using namespace nscad::test::ortho;

namespace {

bool expect_u_outward_square(double distance, double lo, double hi, double area,
                             double tol = 0.0) {
    const Polygon2D out = offset(Polygon2D(u_ccw()), distance);
    ASSERT_FALSE(out.empty());
    ASSERT_TRUE(out.is_ccw());
    ASSERT_EQ(out.size(), std::size_t{4});
    // A positive tol admits a snap at the tie: each corner may move by tol,
    // and the area may move by a frame of that width around the square.
    const double side = hi - lo;
    const double area_tol = tol > 0.0 ? 4.0 * side * tol : kAreaTol;
    ASSERT_NEAR(out.area(), area, area_tol);
    const Point2D want[4] = {{lo, lo}, {hi, lo}, {hi, hi}, {lo, hi}};
    bool matched = false;
    for (std::size_t shift = 0; shift < 4; ++shift) {
        bool same = true;
        for (std::size_t i = 0; i < 4; ++i) {
            const Point2D& got = out.vertices[(shift + i) % 4];
            const bool close = tol > 0.0 ? got.nearly_equals(want[i], tol)
                                          : got.exact_equal(want[i]);
            if (!close) {
                same = false;
            }
        }
        if (same) {
            matched = true;
        }
    }
    ASSERT_TRUE(matched);
    return true;
}

} // namespace

TEST_CASE(ConcaveOrtho_Offset_UOutward2_SquareArea196) {
    // Notch width 4. Distance 2 closes it. The ring is [-2,12]^2, area 196.
    // The uncollapsed formula 72 + 54*2 + 4*4 is the same 196.
    return expect_u_outward_square(-2.0, -2.0, 12.0, 196.0);
}

TEST_CASE(ConcaveOrtho_Offset_UOutward3_SquareArea256) {
    // Distance 3. The notch is closed and the ring is [-3,13]^2, area 256.
    // 72 + 54*3 + 4*9 = 270 counts edges that have already gone.
    return expect_u_outward_square(-3.0, -3.0, 13.0, 256.0);
}

TEST_CASE(ConcaveOrtho_Offset_UOutward2MinusHalfEps_SameSquare) {
    // Notch width 4. Distance 2 - 0.5*eps leaves a gap of eps, the tie.
    // That gap snaps shut, so the ring is the same square as distance 2,
    // within one eps on each corner.
    const double e = policy::GEOMETRIC_EPS;
    return expect_u_outward_square(-(2.0 - 0.5 * e), -2.0, 12.0, 196.0, e);
}

namespace {

bool cyclic_match(const Polygon2D& out, const Point2D* want, std::size_t n, double tol) {
    if (out.size() != n) {
        return false;
    }
    for (std::size_t shift = 0; shift < n; ++shift) {
        bool same = true;
        for (std::size_t i = 0; i < n; ++i) {
            const Point2D& got = out.vertices[(shift + i) % n];
            const bool close = tol > 0.0 ? got.nearly_equals(want[i], tol) : got.exact_equal(want[i]);
            if (!close) {
                same = false;
            }
        }
        if (same) {
            return true;
        }
    }
    return false;
}

bool no_spike(const Polygon2D& p) {
    const std::size_t n = p.size();
    const double eps = policy::GEOMETRIC_EPS;
    for (std::size_t i = 0; i < n; ++i) {
        const Point2D& prev = p.vertices[(i + n - 1) % n];
        const Point2D& v = p.vertices[i];
        const Point2D& next = p.vertices[(i + 1) % n];
        if ((v - prev).length() <= eps) {
            return false;
        }
        if (Geometry::distance_to_segment(prev, v, next) <= eps ||
            Geometry::distance_to_segment(next, prev, v) <= eps) {
            return false;
        }
    }
    return true;
}

bool same_points(const CadEntity& ent, const std::vector<Point2D>& want) {
    if (ent.points().size() != want.size()) {
        return false;
    }
    for (std::size_t i = 0; i < want.size(); ++i) {
        if (!ent.points()[i].exact_equal(want[i])) {
            return false;
        }
    }
    return true;
}

std::vector<Point2D> pinched_strip() {
    return {{0.0, 0.0}, {4.0, 0.0}, {4.0, 2.0}, {8.0, 2.0}, {8.0, 0.0}, {12.0, 0.0},
            {12.0, 6.0}, {8.0, 6.0}, {8.0, 4.0}, {4.0, 4.0}, {4.0, 6.0}, {0.0, 6.0}};
}

} // namespace

TEST_CASE(ConcaveOrtho_Offset_UClockwiseOutward_SameSquares) {
    // CW is reversed, offset, then reversed back: the same squares, CW.
    const double row[2][4] = {{-2.0, -2.0, 12.0, 196.0}, {-3.0, -3.0, 13.0, 256.0}};
    for (const auto& r : row) {
        const Polygon2D out = offset(Polygon2D(reversed(u_ccw())), r[0]);
        ASSERT_FALSE(out.is_ccw());
        ASSERT_EQ(out.size(), std::size_t{4});
        ASSERT_NEAR(out.area(), r[3], kAreaTol);
        const Point2D want[4] = {{r[1], r[1]}, {r[1], r[2]}, {r[2], r[2]}, {r[2], r[1]}};
        ASSERT_TRUE(cyclic_match(out, want, 4, 0.0));
        ASSERT_TRUE(no_spike(out));
    }
    return true;
}

TEST_CASE(ConcaveOrtho_Offset_UOutward2Point5_SquareArea225) {
    // Outward 2.5 crosses the notch by 1. Side 15, area 15*15 = 225.
    const Polygon2D out = offset(Polygon2D(u_ccw()), -2.5);
    ASSERT_TRUE(out.is_ccw());
    ASSERT_EQ(out.size(), std::size_t{4});
    ASSERT_NEAR(out.area(), 225.0, kAreaTol);
    const Point2D want[4] = {{-2.5, -2.5}, {12.5, -2.5}, {12.5, 12.5}, {-2.5, 12.5}};
    ASSERT_TRUE(cyclic_match(out, want, 4, 0.0));
    ASSERT_TRUE(no_spike(out));
    return true;
}

TEST_CASE(ConcaveOrtho_Offset_UOutward2MinusEps_NotchStaysOpen) {
    // Gap left is 2*eps, above the tie. Area 72 + 54*d + 4*d*d, d = 2 - eps.
    const double e = policy::GEOMETRIC_EPS;
    const double d = 2.0 - e;
    const Polygon2D out = offset(Polygon2D(u_ccw()), -d);
    ASSERT_EQ(out.size(), std::size_t{8});
    ASSERT_TRUE(out.is_ccw());
    ASSERT_TRUE(out.is_simple());
    ASSERT_NEAR(out.area(), 72.0 + 54.0 * d + 4.0 * d * d, kAreaTol);
    ASSERT_TRUE(no_spike(out));
    return true;
}

TEST_CASE(ConcaveOrtho_Offset_UOutward1Point5_Area162EightVertices) {
    // Outward 1.5 leaves a gap of 1. No edge collapses. 72 + 81 + 9 = 162.
    const Polygon2D out = offset(Polygon2D(u_ccw()), -1.5);
    ASSERT_EQ(out.size(), std::size_t{8});
    ASSERT_TRUE(out.is_ccw());
    ASSERT_TRUE(out.is_simple());
    ASSERT_NEAR(out.area(), 162.0, kAreaTol);
    ASSERT_TRUE(no_spike(out));
    return true;
}

TEST_CASE(ConcaveOrtho_Offset_UMatchesFilledSquare) {
    // U union the notch rect (3,3)-(7,10) is (0,0)-(10,10). Same ring once closed.
    const double ds[3] = {-2.0, -2.5, -3.0};
    for (double d : ds) {
        const Polygon2D u = offset(Polygon2D(u_ccw()), d);
        const Polygon2D s = offset(Polygon2D(rect(0.0, 0.0, 10.0, 10.0)), d);
        ASSERT_EQ(u.is_ccw(), s.is_ccw());
        ASSERT_TRUE(cyclic_match(u, s.vertices.data(), s.size(), 0.0));
        ASSERT_TRUE(no_spike(u));
    }
    return true;
}

TEST_CASE(ConcaveOrtho_Offset_URotated90Outward3_RotatedSquare) {
    // rot90 is (x,y)->(-y,x) and commutes with a uniform offset.
    const Polygon2D out = offset(Polygon2D(rot90(u_ccw())), -3.0);
    const std::vector<Point2D> want = rot90(rect(-3.0, -3.0, 13.0, 13.0));
    ASSERT_TRUE(out.is_ccw());
    ASSERT_TRUE(cyclic_match(out, want.data(), want.size(), 0.0));
    ASSERT_TRUE(no_spike(out));
    return true;
}

TEST_CASE(ConcaveOrtho_Offset_UTranslated1e6Outward3_TranslatedSquare) {
    // Translation by (1e6, 1e6) commutes with offset. Corners within one eps.
    const double t = 1000000.0;
    const Polygon2D out = offset(Polygon2D(translated(u_ccw(), t, t)), -3.0);
    const Point2D want[4] = {{t - 3.0, t - 3.0}, {t + 13.0, t - 3.0},
                             {t + 13.0, t + 13.0}, {t - 3.0, t + 13.0}};
    ASSERT_TRUE(out.is_ccw());
    ASSERT_TRUE(cyclic_match(out, want, 4, policy::GEOMETRIC_EPS));
    ASSERT_TRUE(no_spike(out));
    return true;
}

TEST_CASE(ConcaveOrtho_OffsetEdges_UAllMinus3_MatchesUniform) {
    // Eight distances of -3 take the same path as offset(-3).
    double dist[8];
    for (double& x : dist) {
        x = -3.0;
    }
    const Polygon2D uniform = offset(Polygon2D(u_ccw()), -3.0);
    const Polygon2D edges = offset_edges(Polygon2D(u_ccw()), dist);
    ASSERT_EQ(edges.size(), uniform.size());
    for (std::size_t i = 0; i < uniform.size(); ++i) {
        ASSERT_TRUE(edges[i].exact_equal(uniform[i]));
    }
    const std::vector<Point2D> variable = Geometry::offset_polygon_variable(u_ccw(), dist);
    ASSERT_EQ(variable.size(), uniform.size());
    for (std::size_t i = 0; i < uniform.size(); ++i) {
        ASSERT_TRUE(variable[i].exact_equal(uniform[i]));
    }
    ASSERT_TRUE(no_spike(uniform));
    return true;
}

TEST_CASE(ConcaveOrtho_Offset_NoZeroWidthSpike) {
    // A 90-degree corner and an input collinear vertex are not a fold.
    const std::vector<Point2D> mid = insert_vertex(l_ccw(), 1, Point2D{3.0, 0.0});
    const std::vector<Point2D> shapes[4] = {l_ccw(), u_ccw(), t_ccw(), mid};
    const double ds[4] = {0.25, 0.5, -0.5, -1.0};
    for (const auto& s : shapes) {
        for (double d : ds) {
            const Polygon2D out = offset(Polygon2D(s), d);
            ASSERT_FALSE(out.empty());
            ASSERT_TRUE(no_spike(out));
        }
        const Polygon2D cw = offset(Polygon2D(reversed(s)), -0.5);
        ASSERT_FALSE(cw.empty());
        ASSERT_TRUE(no_spike(cw));
    }
    const double ed[6] = {0.0, 0.0, 0.5, 0.25, 0.0, 0.0};
    ASSERT_TRUE(no_spike(offset_edges(Polygon2D(l_ccw()), ed)));
    return true;
}

TEST_CASE(ConcaveOrtho_Offset_EntityUOutward2_Square) {
    // Outward 2 is one closed polyline, the square.
    CadDatabase db;
    const uint64_t id = db.add_polyline(u_ccw(), true);
    const std::vector<uint64_t> copies = db.offset_entity(id, -2.0);
    ASSERT_EQ(copies.size(), std::size_t{1});
    const CadEntity* off = db.get_entity(copies[0]);
    ASSERT_TRUE(off != nullptr && off->is_closed());
    ASSERT_EQ(off->points().size(), std::size_t{4});
    const Point2D want[4] = {{-2.0, -2.0}, {12.0, -2.0}, {12.0, 12.0}, {-2.0, 12.0}};
    for (std::size_t i = 0; i < 4; ++i) {
        ASSERT_TRUE(off->points()[i].exact_equal(want[i]));
    }
    return true;
}

TEST_CASE(ConcaveOrtho_OffsetEntity_Strip_TwoPolylines) {
    // Inset 1 writes two closed polylines and keeps the source. Inset 0.5
    // is still one polyline. Inset 2 and the L at inset 1 write nothing.
    const std::vector<Point2D> left = {{3.0, 5.0}, {1.0, 5.0}, {1.0, 1.0}, {3.0, 1.0}};
    const std::vector<Point2D> right = {{9.0, 1.0}, {11.0, 1.0}, {11.0, 5.0}, {9.0, 5.0}};
    const std::vector<Point2D> open05 = {
        {0.5, 0.5}, {3.5, 0.5}, {3.5, 2.5}, {8.5, 2.5}, {8.5, 0.5}, {11.5, 0.5},
        {11.5, 5.5}, {8.5, 5.5}, {8.5, 3.5}, {3.5, 3.5}, {3.5, 5.5}, {0.5, 5.5}};

    CadDatabase db;
    ASSERT_TRUE(db.add_layer(CadLayer{"A"}));
    CadEntity src;
    src.become(EntityType::Polyline);
    src.layer = "A";
    src.color_rgb = 0x336699;
    src.line_weight = 0.25;
    src.fill() = true;
    src.is_closed() = true;
    src.points() = pinched_strip();
    src.fields.push_back(SemanticField{"k1", SemanticValue{}});
    src.fields.back().value.i = 4;
    const uint64_t id = db.add_entity(std::move(src));
    ASSERT_TRUE(id != 0);
    const std::size_t depth = db.undo_depth();
    const std::vector<uint64_t> ids = db.offset_entity(id, 1.0);
    ASSERT_EQ(ids.size(), std::size_t{2});
    ASSERT_EQ(db.last_error(), KernelError::None);
    ASSERT_EQ(db.undo_depth(), depth + 1);
    ASSERT_TRUE(db.get_entity(id) != nullptr);
    ASSERT_TRUE(same_points(*db.get_entity(id), pinched_strip()));
    const CadEntity* a = db.get_entity(ids[0]);
    const CadEntity* b = db.get_entity(ids[1]);
    ASSERT_TRUE(a != nullptr && b != nullptr);
    ASSERT_TRUE(a->is_closed() && b->is_closed());
    ASSERT_TRUE(same_points(*a, left));
    ASSERT_TRUE(same_points(*b, right));
    ASSERT_TRUE(!a->fill() && !b->fill());
    ASSERT_TRUE(a->bulges().empty() && b->bulges().empty());
    ASSERT_EQ(a->layer, std::string{"A"});
    ASSERT_EQ(b->layer, std::string{"A"});
    ASSERT_EQ(a->color_rgb, 0x336699u);
    ASSERT_EQ(b->color_rgb, 0x336699u);
    ASSERT_NEAR(a->line_weight, 0.25, 0.0);
    ASSERT_NEAR(b->line_weight, 0.25, 0.0);
    ASSERT_EQ(a->fields.size(), std::size_t{1});
    ASSERT_EQ(b->fields.size(), std::size_t{1});
    ASSERT_EQ(a->fields[0].key, std::string{"k1"});
    ASSERT_EQ(a->fields[0].value.i, std::int64_t{4});
    ASSERT_EQ(b->fields[0].value.i, std::int64_t{4});
    ASSERT_TRUE(db.undo());
    ASSERT_TRUE(db.get_entity(ids[0]) == nullptr);
    ASSERT_TRUE(db.get_entity(ids[1]) == nullptr);
    ASSERT_TRUE(db.get_entity(id) != nullptr);
    ASSERT_TRUE(db.redo());
    ASSERT_TRUE(same_points(*db.get_entity(ids[0]), left));
    ASSERT_TRUE(same_points(*db.get_entity(ids[1]), right));

    CadDatabase grouped;
    const uint64_t gid = grouped.add_polyline(pinched_strip(), true);
    ASSERT_TRUE(grouped.begin_transaction());
    const std::vector<uint64_t> inside = grouped.offset_entity(gid, 1.0);
    ASSERT_EQ(inside.size(), std::size_t{2});
    ASSERT_TRUE(grouped.in_transaction());
    ASSERT_TRUE(grouped.rollback_transaction());
    ASSERT_TRUE(grouped.get_entity(gid) != nullptr);
    ASSERT_TRUE(grouped.get_entity(inside[0]) == nullptr);
    ASSERT_TRUE(grouped.get_entity(inside[1]) == nullptr);

    std::vector<Point2D> cw = pinched_strip();
    std::reverse(cw.begin(), cw.end());
    CadDatabase turned;
    const uint64_t cid = turned.add_polyline(cw, true);
    const std::vector<uint64_t> cw_ids = turned.offset_entity(cid, 1.0);
    ASSERT_EQ(cw_ids.size(), std::size_t{2});
    const std::vector<Point2D> cw_left = {{3.0, 1.0}, {1.0, 1.0}, {1.0, 5.0}, {3.0, 5.0}};
    const std::vector<Point2D> cw_right = {{9.0, 5.0}, {11.0, 5.0}, {11.0, 1.0}, {9.0, 1.0}};
    ASSERT_TRUE(same_points(*turned.get_entity(cw_ids[0]), cw_left));
    ASSERT_TRUE(same_points(*turned.get_entity(cw_ids[1]), cw_right));

    CadDatabase open;
    const uint64_t oid = open.add_polyline(pinched_strip(), true);
    const std::vector<uint64_t> one = open.offset_entity(oid, 0.5);
    ASSERT_EQ(one.size(), std::size_t{1});
    ASSERT_TRUE(same_points(*open.get_entity(one[0]), open05));

    CadDatabase none;
    const uint64_t nid = none.add_polyline(pinched_strip(), true);
    const std::size_t none_depth = none.undo_depth();
    ASSERT_TRUE(none.offset_entity(nid, 2.0).empty());
    ASSERT_EQ(none.last_error(), KernelError::DegeneratePolyline);
    ASSERT_EQ(none.undo_depth(), none_depth);
    ASSERT_EQ(none.size(), std::size_t{1});
    ASSERT_EQ(none.add_line({0.0, 0.0}, {1.0, 0.0}), nid + 1);

    CadDatabase arm;
    const uint64_t lid = arm.add_polyline(l_ccw(), true);
    ASSERT_TRUE(arm.offset_entity(lid, 1.0).empty());
    ASSERT_EQ(arm.last_error(), KernelError::DegeneratePolyline);
    ASSERT_EQ(arm.size(), std::size_t{1});
    ASSERT_EQ(arm.add_line({0.0, 0.0}, {1.0, 0.0}), lid + 1);

    for (const bool in_txn : {false, true}) {
        CadDatabase limited;
        const uint64_t sid = limited.add_polyline(pinched_strip(), true);
        limited.set_entity_limit(limited.size() + 1);
        if (in_txn) {
            ASSERT_TRUE(limited.begin_transaction());
        }
        const std::size_t before = limited.size();
        const std::size_t deltas = limited.transaction_delta_count();
        ASSERT_TRUE(limited.offset_entity(sid, 1.0).empty());
        ASSERT_EQ(limited.last_error(), KernelError::EntityLimitExceeded);
        ASSERT_EQ(limited.size(), before);
        ASSERT_EQ(limited.transaction_delta_count(), deltas);
        ASSERT_TRUE(same_points(*limited.get_entity(sid), pinched_strip()));
        if (in_txn) {
            ASSERT_TRUE(limited.rollback_transaction());
        }
        ASSERT_EQ(limited.add_line({0.0, 0.0}, {1.0, 0.0}), sid + 1);
    }
    return true;
}
