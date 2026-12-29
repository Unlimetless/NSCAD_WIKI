// Near-collinear boolean contract (R5a packet 2a).
//
// An edge pair is collinear when both endpoints of each edge lie within
// GEOMETRIC_EPS of the other edge's supporting line. The distance is
// |cross| / length and the comparison is closed. Area expectations are the
// exact shoelace of the stored doubles (integer significand times a power
// of two), not Polygon2D::area.
#include "test_framework.h"
#include "kernel.h"
#include "nscad/precision.hpp"
#include "geometry/concave_ortho_shapes.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <utility>
#include <vector>

using namespace nscad::kernel;
using nscad::test::ortho::u_ccw;

namespace {

struct Big {
    bool neg = false;
    std::vector<std::uint32_t> limbs;
    void trim() {
        while (!limbs.empty() && limbs.back() == 0u) {
            limbs.pop_back();
        }
        if (limbs.empty()) {
            neg = false;
        }
    }
};

Big big_u64(std::uint64_t value) {
    Big out;
    if (value == 0u) {
        return out;
    }
    out.limbs.push_back(static_cast<std::uint32_t>(value));
    value >>= 32u;
    if (value != 0u) {
        out.limbs.push_back(static_cast<std::uint32_t>(value));
    }
    return out;
}

int cmp_abs(const Big& a, const Big& b) {
    if (a.limbs.size() != b.limbs.size()) {
        return a.limbs.size() < b.limbs.size() ? -1 : 1;
    }
    for (std::size_t i = a.limbs.size(); i-- > 0;) {
        if (a.limbs[i] != b.limbs[i]) {
            return a.limbs[i] < b.limbs[i] ? -1 : 1;
        }
    }
    return 0;
}

Big add_abs(Big a, const Big& b) {
    std::uint64_t carry = 0;
    const std::size_t n = std::max(a.limbs.size(), b.limbs.size());
    a.limbs.resize(n, 0u);
    for (std::size_t i = 0; i < n; ++i) {
        const std::uint64_t bv = i < b.limbs.size() ? b.limbs[i] : 0u;
        carry += static_cast<std::uint64_t>(a.limbs[i]) + bv;
        a.limbs[i] = static_cast<std::uint32_t>(carry);
        carry >>= 32u;
    }
    if (carry != 0u) {
        a.limbs.push_back(static_cast<std::uint32_t>(carry));
    }
    return a;
}

Big sub_abs(Big a, const Big& b) {
    std::int64_t borrow = 0;
    for (std::size_t i = 0; i < a.limbs.size(); ++i) {
        const std::int64_t bv = i < b.limbs.size() ? static_cast<std::int64_t>(b.limbs[i]) : 0;
        std::int64_t v = static_cast<std::int64_t>(a.limbs[i]) - bv - borrow;
        if (v < 0) {
            v += static_cast<std::int64_t>(0x100000000LL);
            borrow = 1;
        } else {
            borrow = 0;
        }
        a.limbs[i] = static_cast<std::uint32_t>(v);
    }
    a.trim();
    return a;
}

Big add_signed(Big a, Big b) {
    if (a.neg == b.neg) {
        const bool neg = a.neg;
        Big sum = add_abs(std::move(a), b);
        sum.neg = neg && !sum.limbs.empty();
        return sum;
    }
    if (cmp_abs(a, b) >= 0) {
        const bool neg = a.neg;
        Big sum = sub_abs(std::move(a), b);
        sum.neg = neg && !sum.limbs.empty();
        return sum;
    }
    const bool neg = b.neg;
    Big sum = sub_abs(std::move(b), a);
    sum.neg = neg && !sum.limbs.empty();
    return sum;
}

Big shl_bits(Big a, int bits) {
    if (a.limbs.empty() || bits <= 0) {
        return a;
    }
    const int words = bits / 32;
    const int rem = bits % 32;
    if (words > 0) {
        a.limbs.insert(a.limbs.begin(), static_cast<std::size_t>(words), 0u);
    }
    if (rem > 0) {
        std::uint32_t carry = 0;
        for (std::uint32_t& word : a.limbs) {
            const std::uint32_t next = word >> (32 - rem);
            word = static_cast<std::uint32_t>((word << rem) | carry);
            carry = next;
        }
        if (carry != 0u) {
            a.limbs.push_back(carry);
        }
    }
    return a;
}

struct Term {
    Big mag;
    int pow2 = 0;
};

Term from_double(double x) {
    Term t;
    if (std::fpclassify(x) == FP_ZERO) {
        return t;
    }
    int be = 0;
    const double frac = std::frexp(x, &be);
    const auto bits = static_cast<std::int64_t>(std::ldexp(frac, 53));
    const std::uint64_t abs_bits =
        bits < 0 ? static_cast<std::uint64_t>(-bits) : static_cast<std::uint64_t>(bits);
    t.mag = big_u64(abs_bits);
    t.mag.neg = bits < 0;
    t.pow2 = be - 53;
    return t;
}

Term mul_term(const Term& a, const Term& b) {
    Term r;
    r.pow2 = a.pow2 + b.pow2;
    if (a.mag.limbs.empty() || b.mag.limbs.empty()) {
        return r;
    }
    r.mag.neg = a.mag.neg != b.mag.neg;
    std::vector<std::uint64_t> acc(a.mag.limbs.size() + b.mag.limbs.size(), 0u);
    for (std::size_t i = 0; i < a.mag.limbs.size(); ++i) {
        std::uint64_t carry = 0;
        for (std::size_t j = 0; j < b.mag.limbs.size(); ++j) {
            const std::uint64_t v = acc[i + j] + carry +
                static_cast<std::uint64_t>(a.mag.limbs[i]) * b.mag.limbs[j];
            acc[i + j] = v & 0xffffffffu;
            carry = v >> 32u;
        }
        acc[i + b.mag.limbs.size()] += carry;
    }
    std::uint64_t spill = 0;
    for (std::uint64_t& word : acc) {
        spill += word;
        word = spill & 0xffffffffu;
        spill >>= 32u;
    }
    for (const std::uint64_t word : acc) {
        r.mag.limbs.push_back(static_cast<std::uint32_t>(word));
    }
    while (spill != 0u) {
        r.mag.limbs.push_back(static_cast<std::uint32_t>(spill));
        spill >>= 32u;
    }
    r.mag.trim();
    return r;
}

Term add_term(Term a, Term b) {
    if (a.mag.limbs.empty()) {
        return b;
    }
    if (b.mag.limbs.empty()) {
        return a;
    }
    if (a.pow2 < b.pow2) {
        std::swap(a, b);
    }
    a.mag = shl_bits(std::move(a.mag), a.pow2 - b.pow2);
    a.pow2 = b.pow2;
    a.mag = add_signed(std::move(a.mag), b.mag);
    return a;
}

double term_to_double(const Term& t) {
    if (t.mag.limbs.empty()) {
        return 0.0;
    }
    auto bit = [&](int index) -> int {
        if (index < 0) {
            return 0;
        }
        const std::size_t word = static_cast<std::size_t>(index) / 32u;
        if (word >= t.mag.limbs.size()) {
            return 0;
        }
        return static_cast<int>((t.mag.limbs[word] >> (index % 32)) & 1u);
    };
    int top = static_cast<int>(t.mag.limbs.size()) * 32 - 1;
    while (top >= 0 && bit(top) == 0) {
        --top;
    }
    if (top < 0) {
        return 0.0;
    }
    const int keep = top >= 52 ? 52 : top;
    std::uint64_t mant = 0;
    for (int k = 0; k <= keep; ++k) {
        mant = (mant << 1u) | static_cast<std::uint64_t>(bit(top - k));
    }
    const int kept = keep + 1;
    int exp = t.pow2 + top - (kept - 1);
    if (top >= 53) {
        const int round_bit = top - 53;
        if (bit(round_bit) != 0) {
            bool sticky = false;
            for (int i = round_bit - 1; i >= 0; --i) {
                if (bit(i) != 0) {
                    sticky = true;
                    break;
                }
            }
            if (sticky || (mant & 1ull) != 0ull) {
                ++mant;
                if (mant == (1ull << 53u)) {
                    mant >>= 1u;
                    ++exp;
                }
            }
        }
    }
    const double value = std::ldexp(static_cast<double>(mant), exp);
    return t.mag.neg ? -value : value;
}

// Positive shoelace of the stored vertices. The fan is anchored at the
// first vertex so each factor is a difference of two stored doubles.
double exact_area(const std::vector<Point2D>& pts) {
    if (pts.size() < 3) {
        return 0.0;
    }
    Term sum;
    const Point2D& origin = pts[0];
    for (std::size_t i = 1; i + 1 < pts.size(); ++i) {
        const Term xi = from_double(pts[i].x - origin.x);
        const Term yi = from_double(pts[i].y - origin.y);
        const Term xj = from_double(pts[i + 1].x - origin.x);
        const Term yj = from_double(pts[i + 1].y - origin.y);
        Term right = mul_term(xj, yi);
        right.mag.neg = !right.mag.neg && !right.mag.limbs.empty();
        sum = add_term(sum, add_term(mul_term(xi, yj), right));
    }
    sum.pow2 -= 1;
    sum.mag.neg = false;
    return term_to_double(sum);
}

double exact_sum(const std::vector<Point2D>& a, const std::vector<Point2D>& b) {
    Term left;
    Term right;
    auto accumulate = [](Term& dest, const std::vector<Point2D>& pts) {
        if (pts.size() < 3) {
            return;
        }
        Term sum;
        const Point2D& origin = pts[0];
        for (std::size_t i = 1; i + 1 < pts.size(); ++i) {
            const Term xi = from_double(pts[i].x - origin.x);
            const Term yi = from_double(pts[i].y - origin.y);
            const Term xj = from_double(pts[i + 1].x - origin.x);
            const Term yj = from_double(pts[i + 1].y - origin.y);
            Term neg = mul_term(xj, yi);
            neg.mag.neg = !neg.mag.neg && !neg.mag.limbs.empty();
            sum = add_term(sum, add_term(mul_term(xi, yj), neg));
        }
        sum.pow2 -= 1;
        sum.mag.neg = false;
        dest = sum;
    };
    accumulate(left, a);
    accumulate(right, b);
    return term_to_double(add_term(left, right));
}

bool same_double(double a, double b) {
    return Point2D{a, 0.0}.exact_equal(Point2D{b, 0.0});
}

bool area_matches(double got, double exact) {
    const double scale = std::max(std::abs(got), std::abs(exact));
    const double ulp = std::nextafter(scale, std::numeric_limits<double>::infinity()) - scale;
    return std::abs(got - exact) <= ulp * 16.0;
}

std::vector<Point2D> shifted(std::vector<Point2D> poly, double delta) {
    for (Point2D& v : poly) {
        v.x += delta;
        v.y += delta;
    }
    return poly;
}

std::vector<Point2D> rect4(double x0, double y0, double x1, double y1) {
    return {{x0, y0}, {x1, y0}, {x1, y1}, {x0, y1}};
}

std::size_t vertex_count(const PolyBoolResult& result) {
    std::size_t n = 0;
    for (const auto& loop : result.polygons) {
        n += loop.size();
    }
    return n;
}

bool vertices_are(const PolyBoolResult& result, const std::vector<Point2D>& allowed) {
    for (const auto& loop : result.polygons) {
        for (const Point2D& v : loop) {
            bool found = false;
            for (const Point2D& p : allowed) {
                if (v.exact_equal(p)) {
                    found = true;
                    break;
                }
            }
            if (!found) {
                return false;
            }
        }
    }
    return true;
}

bool vertices_are_either(const PolyBoolResult& result,
                         const std::vector<Point2D>& a,
                         const std::vector<Point2D>& b) {
    std::vector<Point2D> allowed = a;
    allowed.insert(allowed.end(), b.begin(), b.end());
    return vertices_are(result, allowed);
}

double line_distance(const Point2D& point, const Point2D& origin, const Point2D& dir, double len) {
    return std::abs((point - origin).cross(dir)) / len;
}

bool oracle_sane() {
    const double unit = exact_area(rect4(0.0, 0.0, 1.0, 1.0));
    if (!same_double(unit, 1.0)) {
        return false;
    }
    const double u = exact_area(u_ccw());
    if (!same_double(u, 72.0)) {
        return false;
    }
    const auto a = rect4(0.0, 0.0, 10.0, 4.0);
    const auto b = rect4(0.0, 4.0, 10.0, 6.0);
    if (!same_double(exact_sum(a, b), 60.0)) {
        return false;
    }
    return true;
}

bool expect_disjoint_union(const std::vector<Point2D>& subject,
                           const std::vector<Point2D>& clip,
                           double union_area,
                           std::size_t union_vertices,
                           double difference_area,
                           std::size_t difference_vertices) {
    const auto uni = polygon_boolean(subject, clip, PolygonBoolOp::Union);
    ASSERT_EQ(uni.error, KernelError::None);
    ASSERT_EQ(uni.polygons.size(), std::size_t{2});
    ASSERT_EQ(uni.shapes.size(), std::size_t{2});
    ASSERT_EQ(vertex_count(uni), union_vertices);
    ASSERT_TRUE(area_matches(uni.total_shape_area(), union_area));
    ASSERT_TRUE(vertices_are_either(uni, subject, clip));

    const auto inter = polygon_boolean(subject, clip, PolygonBoolOp::Intersection);
    ASSERT_EQ(inter.error, KernelError::None);
    ASSERT_TRUE(inter.empty());

    const auto diff = polygon_boolean(subject, clip, PolygonBoolOp::Difference);
    ASSERT_EQ(diff.error, KernelError::None);
    ASSERT_EQ(diff.polygons.size(), std::size_t{1});
    ASSERT_EQ(vertex_count(diff), difference_vertices);
    ASSERT_TRUE(area_matches(diff.total_shape_area(), difference_area));
    ASSERT_TRUE(vertices_are(diff, subject));
    return true;
}

} // namespace

// TEST_CASE pastes the name into an identifier, so a hyphen in the
// contract name is registered as a string instead.
#define CONTRACT_TEST(id, name_str) \
    static bool id(); \
    namespace { \
        struct Registrar_##id { \
            Registrar_##id() { \
                ::nscad::test::TestRunner::instance().register_test(name_str, id); \
            } \
        } registrar_##id; \
    } \
    static bool id()

CONTRACT_TEST(test_gap_1e4, "Boolean_Gap1e-4_AxisAligned_StableThrough1e8") {
    // Two axis-aligned rectangles separated by 1e-4. The gap stays disjoint
    // through the envelope. Union area is the sum of the stored areas (60).
    ASSERT_TRUE(oracle_sane());
    const double gap = 1e-4;
    const double shifts[] = {0.0, 1e5, -1e5, 1e7, -1e7, 1e8 - 1e3, -(1e8 - 1e3)};
    for (const double shift : shifts) {
        const auto subject = shifted(rect4(0.0, 0.0, 10.0, 4.0), shift);
        const auto clip = shifted(rect4(0.0, 4.0 + gap, 10.0, 6.0 + gap), shift);
        const double union_area = exact_sum(subject, clip);
        const double subject_area = exact_area(subject);
        ASSERT_TRUE(same_double(union_area, 60.0));
        ASSERT_TRUE(same_double(subject_area, 40.0));
        if (!expect_disjoint_union(subject, clip, union_area, 8, subject_area, 4)) {
            return false;
        }
    }
    return true;
}

CONTRACT_TEST(test_opening_1e6, "Boolean_Opening_Angle1e-6_Length10_NoSplit") {
    // Same subject. The clip's far end is 1e-5 above its near end (angle
    // 1e-6) and the near gap is 1e-4. Both ends are outside GEOMETRIC_EPS,
    // so the pair is transversal and the crossing stays off the segments.
    ASSERT_TRUE(oracle_sane());
    const double gap = 1e-4;
    const double rise = 1e-5;
    const double shifts[] = {0.0, 1e8 - 1e3, -(1e8 - 1e3)};
    for (const double shift : shifts) {
        const auto subject = shifted(rect4(0.0, 0.0, 10.0, 4.0), shift);
        std::vector<Point2D> clip = {
            {0.0, 4.0 + gap},
            {10.0, 4.0 + gap + rise},
            {10.0, 6.0 + gap + rise},
            {0.0, 6.0 + gap}
        };
        clip = shifted(std::move(clip), shift);
        const double union_area = exact_sum(subject, clip);
        ASSERT_TRUE(same_double(union_area, 60.0));
        const auto uni = polygon_boolean(subject, clip, PolygonBoolOp::Union);
        ASSERT_EQ(uni.error, KernelError::None);
        ASSERT_EQ(uni.polygons.size(), std::size_t{2});
        ASSERT_TRUE(area_matches(uni.total_shape_area(), union_area));
        ASSERT_TRUE(vertices_are_either(uni, subject, clip));
        const auto inter = polygon_boolean(subject, clip, PolygonBoolOp::Intersection);
        ASSERT_EQ(inter.error, KernelError::None);
        ASSERT_TRUE(inter.empty());
    }
    return true;
}

CONTRACT_TEST(test_endpoint_touch, "Boolean_EndpointTouch_Angle1e-6_TwoPieces") {
    // Length 100. The far end of the clip lies on the subject corner and the
    // near end is 1e-4 above it (angle 1e-6). A point touch is two pieces.
    ASSERT_TRUE(oracle_sane());
    const double gap = 1e-4;
    const double shifts[] = {0.0, 1e8 - 1e3, -(1e8 - 1e3)};
    for (const double shift : shifts) {
        const auto subject = shifted(rect4(0.0, 0.0, 100.0, 4.0), shift);
        std::vector<Point2D> clip = {
            {0.0, 4.0 + gap},
            {100.0, 4.0},
            {100.0, 6.0},
            {0.0, 6.0 + gap}
        };
        clip = shifted(std::move(clip), shift);
        const double union_area = exact_sum(subject, clip);
        ASSERT_TRUE(same_double(union_area, 600.0));
        if (!expect_disjoint_union(subject, clip, union_area, 8, exact_area(subject), 4)) {
            return false;
        }
    }
    return true;
}

CONTRACT_TEST(test_u_tilt, "Boolean_UTilt1e-9_OutputStableWhenRiseVanishes") {
    // U with the pocket step, and a mate whose floor rises 3e-9 over 3 m.
    // At +/- (1e8 - 1e3) that rise is below half an ULP and the stored edge
    // is horizontal. The union stays 12 vertices and the areas still add.
    ASSERT_TRUE(oracle_sane());
    const double gap = 1e-4;
    const double rise = 3e-9;
    const double shifts[] = {0.0, 1e8 - 1e3, -(1e8 - 1e3)};
    for (const double shift : shifts) {
        const auto subject = shifted(u_ccw(), shift);
        std::vector<Point2D> mate = {
            {3.5, 3.0 + gap},
            {6.5, 3.0 + gap + rise},
            {6.5, 8.0},
            {3.5, 8.0}
        };
        mate = shifted(std::move(mate), shift);
        const double union_area = exact_sum(subject, mate);
        const auto uni = polygon_boolean(subject, mate, PolygonBoolOp::Union);
        ASSERT_EQ(uni.error, KernelError::None);
        ASSERT_EQ(uni.polygons.size(), std::size_t{2});
        ASSERT_EQ(vertex_count(uni), std::size_t{12});
        ASSERT_TRUE(area_matches(uni.total_shape_area(), union_area));
        const auto inter = polygon_boolean(subject, mate, PolygonBoolOp::Intersection);
        ASSERT_EQ(inter.error, KernelError::None);
        ASSERT_TRUE(inter.empty());
    }
    return true;
}

TEST_CASE(Boolean_NearCollinear_PerpDistanceMatchesSegmentsOverlap) {
    // A 10 m edge pair at 1e-9 rad. Collinear means both endpoints of each
    // edge are within GEOMETRIC_EPS of the other line (|cross| / length,
    // closed). That is segments_overlap's perpendicular-distance rule, in
    // both directions. The absolute cross product of this pair is above
    // MIN_LEN_SQ, which is the branch the distance test replaces.
    ASSERT_TRUE(oracle_sane());
    const double eps = policy::GEOMETRIC_EPS;
    const double rise = 10.0 * 1e-9;
    const auto subject = rect4(0.0, -4.0, 10.0, 0.0);
    const Point2D a1 = subject[2];
    const Point2D a2 = subject[3];
    const Point2D da = a2 - a1;
    const double len_a = da.length();

    auto classify = [&](const Point2D& b1, const Point2D& b2, bool& collinear, bool& overlap) -> bool {
        const Point2D db = b2 - b1;
        const double len_b = db.length();
        const double db1 = line_distance(b1, a1, da, len_a);
        const double db2 = line_distance(b2, a1, da, len_a);
        const double da1 = line_distance(a1, b1, db, len_b);
        const double da2 = line_distance(a2, b1, db, len_b);
        collinear = db1 <= eps && db2 <= eps && da1 <= eps && da2 <= eps;
        overlap = Geometry::segments_overlap(a1, a2, b1, b2);
        const bool overlap_rev = Geometry::segments_overlap(b1, b2, a1, a2);
        ASSERT_EQ(overlap, collinear);
        ASSERT_EQ(overlap_rev, collinear);
        ASSERT_TRUE(std::abs(da.cross(db)) > policy::MIN_LEN_SQ);
        return true;
    };

    ASSERT_FALSE(Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{100.0, 0.0},
                                            Point2D{0.0, 0.0}, Point2D{1.0, 5e-8}));
    ASSERT_FALSE(Geometry::segments_overlap(Point2D{0.0, 0.0}, Point2D{1.0, 5e-8},
                                            Point2D{0.0, 0.0}, Point2D{100.0, 0.0}));

    auto edge_pair = [&](double y0, double y1) {
        return std::vector<Point2D>{{0.0, y0}, {10.0, y1}, {10.0, y1 + 2.0}, {0.0, y0 + 2.0}};
    };

    bool collinear = false;
    bool overlap = false;
    const double below = 0.5 * eps;
    const auto below_clip = edge_pair(below, below + rise);
    if (!classify(below_clip[0], below_clip[1], collinear, overlap)) {
        return false;
    }
    ASSERT_TRUE(collinear);
    ASSERT_TRUE(overlap);

    const double y_exact = eps;
    const auto exact_clip = edge_pair(y_exact - rise, y_exact);
    if (!classify(exact_clip[0], exact_clip[1], collinear, overlap)) {
        return false;
    }
    const double far = line_distance(exact_clip[1], a1, da, len_a);
    ASSERT_TRUE(same_double(far, eps));
    ASSERT_TRUE(collinear);
    ASSERT_TRUE(overlap);

    const double above = std::nextafter(eps, 1.0);
    const auto above_clip = edge_pair(above, above + rise);
    if (!classify(above_clip[0], above_clip[1], collinear, overlap)) {
        return false;
    }
    ASSERT_FALSE(collinear);
    ASSERT_FALSE(overlap);
    const auto above_union = polygon_boolean(subject, above_clip, PolygonBoolOp::Union);
    ASSERT_EQ(above_union.error, KernelError::None);
    ASSERT_EQ(above_union.polygons.size(), std::size_t{2});
    ASSERT_TRUE(area_matches(above_union.total_shape_area(), exact_sum(subject, above_clip)));

    // Ends at +/- (rise / 2), so the pair crosses inside the 1 um band.
    // The distance rule is collinear: the difference keeps the subject
    // vertices and does not insert the transversal crossing.
    const double half_rise = 0.5 * rise;
    const auto cross_clip = edge_pair(half_rise, -half_rise);
    if (!classify(cross_clip[0], cross_clip[1], collinear, overlap)) {
        return false;
    }
    ASSERT_TRUE(collinear);
    ASSERT_TRUE(overlap);
    const auto diff = polygon_boolean(subject, cross_clip, PolygonBoolOp::Difference);
    ASSERT_EQ(diff.error, KernelError::None);
    ASSERT_EQ(vertex_count(diff), std::size_t{4});
    ASSERT_TRUE(vertices_are(diff, subject));
    ASSERT_TRUE(area_matches(diff.total_shape_area(), exact_area(subject)));
    const auto inter = polygon_boolean(subject, cross_clip, PolygonBoolOp::Intersection);
    ASSERT_EQ(inter.error, KernelError::None);
    ASSERT_TRUE(inter.empty());
    return true;
}
