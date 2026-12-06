// Placement stability of a thin boolean loop (R5b packet 2).
//
// A 2*GEOMETRIC_EPS overlap is empty at every placement. A 3*GEOMETRIC_EPS
// overlap stays a rectangle. The width is measured on the loop, so the
// decision does not follow the rounded shoelace area. A 0.5*GEOMETRIC_EPS
// gap union is one axis-aligned region; area 28 is compared with the same
// window as ConcaveOrtho_Near_LGapHalfEps_UnionOneRegion (contact length
// 4 times GEOMETRIC_EPS).
//
// Both windings, quarter-turns 0/90/180/270, and both operand orders.
// Origins are 0, 1e4, 1e6, 1e7, 9.9e7, and the envelope: the shape is
// shifted so its largest x and its largest y equal MAX_COORDINATE.
#include "test_framework.h"
#include "kernel.h"

#include <algorithm>
#include <cstddef>
#include <iostream>
#include <utility>
#include <vector>

using namespace nscad::kernel;

namespace {

struct Place {
    const char* name;
    double origin;
    bool envelope;
};

const Place kPlaces[] = {
    {"0", 0.0, false},
    {"1e4", 1.0e4, false},
    {"1e6", 1.0e6, false},
    {"1e7", 1.0e7, false},
    {"9.9e7", 9.9e7, false},
    {"envelope", 0.0, true},
};

std::vector<Point2D> l_ring() {
    return {{0.0, 0.0}, {6.0, 0.0}, {6.0, 2.0}, {2.0, 2.0}, {2.0, 6.0}, {0.0, 6.0}};
}

std::vector<Point2D> rect(double x0, double y0, double x1, double y1) {
    return {{x0, y0}, {x1, y0}, {x1, y1}, {x0, y1}};
}

std::vector<Point2D> partial_overlap() {
    const double h = 2.0 * policy::GEOMETRIC_EPS;
    return rect(1.0, -1.0, 5.0, h);
}

std::vector<Point2D> full_overlap(double height) {
    auto ring = rect(0.0, -3.0, 6.0, 0.0);
    for (auto& v : ring) {
        v.y += height;
    }
    return ring;
}

std::vector<Point2D> half_eps_gap() {
    const double g = 0.5 * policy::GEOMETRIC_EPS;
    return rect(1.0, -2.0 - g, 5.0, -g);
}

std::vector<Point2D> turn(std::vector<Point2D> ring, int quarters) {
    for (int q = 0; q < quarters; ++q) {
        for (auto& v : ring) {
            const double x = v.x;
            v.x = -v.y;
            v.y = x;
        }
    }
    return ring;
}

void translate(std::vector<Point2D>& ring, double dx, double dy) {
    for (auto& v : ring) {
        v.x += dx;
        v.y += dy;
    }
}

void place_pair(std::vector<Point2D>& subject, std::vector<Point2D>& clip, int quarters, bool cw,
                const Place& place) {
    subject = turn(std::move(subject), quarters);
    clip = turn(std::move(clip), quarters);
    if (cw) {
        std::reverse(subject.begin(), subject.end());
        std::reverse(clip.begin(), clip.end());
    }
    double dx = place.origin;
    double dy = place.origin;
    if (place.envelope) {
        double max_x = subject[0].x;
        double max_y = subject[0].y;
        const std::vector<Point2D>* rings[2] = {&subject, &clip};
        for (const std::vector<Point2D>* ring : rings) {
            for (const Point2D& v : *ring) {
                if (v.x > max_x) {
                    max_x = v.x;
                }
                if (v.y > max_y) {
                    max_y = v.y;
                }
            }
        }
        dx = policy::MAX_COORDINATE - max_x;
        dy = policy::MAX_COORDINATE - max_y;
    }
    translate(subject, dx, dy);
    translate(clip, dx, dy);
}

bool axis_aligned(const std::vector<Point2D>& ring) {
    const std::size_t n = ring.size();
    if (n < 3) {
        return false;
    }
    for (std::size_t i = 0; i < n; ++i) {
        const Point2D& p = ring[i];
        const Point2D& q = ring[(i + 1) % n];
        const bool share_x = Point2D{p.x, 0.0}.exact_equal(Point2D{q.x, 0.0});
        const bool share_y = Point2D{p.y, 0.0}.exact_equal(Point2D{q.y, 0.0});
        if (!share_x && !share_y) {
            return false;
        }
    }
    return true;
}

void relative_spans(const std::vector<Point2D>& ring, double& thin, double& thick) {
    const Point2D origin = ring[0];
    double min_x = 0.0;
    double max_x = 0.0;
    double min_y = 0.0;
    double max_y = 0.0;
    for (const Point2D& v : ring) {
        const double x = v.x - origin.x;
        const double y = v.y - origin.y;
        if (x < min_x) {
            min_x = x;
        }
        if (x > max_x) {
            max_x = x;
        }
        if (y < min_y) {
            min_y = y;
        }
        if (y > max_y) {
            max_y = y;
        }
    }
    const double width = max_x - min_x;
    const double height = max_y - min_y;
    if (width < height) {
        thin = width;
        thick = height;
    } else {
        thin = height;
        thick = width;
    }
}

bool complain(const char* what, int quarters, bool cw, bool swapped, const Place& place) {
    std::cerr << "  " << what << " rot=" << (quarters * 90) << " winding=" << (cw ? "cw" : "ccw")
              << " order=" << (swapped ? "swap" : "fwd") << " origin=" << place.name << "\n";
    return false;
}

bool expect_empty(std::vector<Point2D> subject, std::vector<Point2D> clip, int quarters, bool cw,
                  bool swapped, const Place& place) {
    place_pair(subject, clip, quarters, cw, place);
    const PolyBoolResult result =
        polygon_boolean(swapped ? clip : subject, swapped ? subject : clip, PolygonBoolOp::Intersection);
    if (result.error != KernelError::None || !result.polygons.empty() || !result.shapes.empty()) {
        return complain("expected empty intersection", quarters, cw, swapped, place);
    }
    return true;
}

bool expect_rectangle(std::vector<Point2D> subject, std::vector<Point2D> clip, int quarters, bool cw,
                      bool swapped, const Place& place) {
    place_pair(subject, clip, quarters, cw, place);
    const PolyBoolResult result =
        polygon_boolean(swapped ? clip : subject, swapped ? subject : clip, PolygonBoolOp::Intersection);
    if (result.error != KernelError::None || result.shapes.size() != 1 || result.polygons.size() != 1 ||
        !result.shapes[0].holes.empty() || result.polygons[0].size() != 4 ||
        !axis_aligned(result.polygons[0])) {
        return complain("expected one axis-aligned rectangle", quarters, cw, swapped, place);
    }
    double thin = 0.0;
    double thick = 0.0;
    relative_spans(result.polygons[0], thin, thick);
    const double e = policy::GEOMETRIC_EPS;
    if (!(thin > 2.5 * e) || !(thin < 3.5 * e) || !(thick > 5.0) || !(thick < 7.0)) {
        return complain("rectangle span is not the 3*eps overlap", quarters, cw, swapped, place);
    }
    return true;
}

bool expect_gap_union(std::vector<Point2D> subject, std::vector<Point2D> clip, int quarters, bool cw,
                      bool swapped, const Place& place) {
    place_pair(subject, clip, quarters, cw, place);
    const PolyBoolResult result =
        polygon_boolean(swapped ? clip : subject, swapped ? subject : clip, PolygonBoolOp::Union);
    std::size_t holes = 0;
    for (const auto& shape : result.shapes) {
        holes += shape.holes.size();
    }
    const double window = 4.0 * policy::GEOMETRIC_EPS;
    if (result.error != KernelError::None || result.shapes.size() != 1 || holes != 0 ||
        result.polygons.size() != 1 || !axis_aligned(result.polygons[0]) ||
        std::abs(result.total_shape_area() - 28.0) > window) {
        return complain("expected axis-aligned gap union", quarters, cw, swapped, place);
    }
    return true;
}

template <typename BuildClip, typename Check>
bool every_pose(BuildClip build, Check check) {
    for (const Place& place : kPlaces) {
        for (int quarters = 0; quarters < 4; ++quarters) {
            for (const bool cw : {false, true}) {
                for (const bool swapped : {false, true}) {
                    if (!check(l_ring(), build(), quarters, cw, swapped, place)) {
                        return false;
                    }
                }
            }
        }
    }
    return true;
}

} // namespace

TEST_CASE(Placement_PartialOverlap2Eps_IntersectionEmpty) {
    return every_pose(partial_overlap, expect_empty);
}

TEST_CASE(Placement_FullEdgeOverlap2Eps_IntersectionEmpty) {
    return every_pose([]() { return full_overlap(2.0 * policy::GEOMETRIC_EPS); }, expect_empty);
}

TEST_CASE(Placement_FullEdgeOverlap3Eps_IntersectionRectangle) {
    return every_pose([]() { return full_overlap(3.0 * policy::GEOMETRIC_EPS); }, expect_rectangle);
}

TEST_CASE(Placement_GapHalfEps_UnionAxisAligned) {
    return every_pose(half_eps_gap, expect_gap_union);
}
