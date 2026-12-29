// GEOMETRIC_EPS boundary contract (R5a packet 2c).
//
// Exactly GEOMETRIC_EPS is the same place: on an edge, on a vertex,
// and on a chain join. Region membership is closed (<=). A collinear
// split at exactly GEOMETRIC_EPS is the endpoint, not a new vertex.
// Edge ends in the boolean output are the stored input vertices.
// Area expectations are the exact shoelace of the stored doubles
// (integer significand times a power of two), not Polygon2D::area.
//
// The gap pair is the gap-lock pair: a 4 by 4 square and a 4 by 2
// square (areas 16 and 8). The bridged union is 24 + 4*gap. The gap
// coordinate sits on y = 0 so the stored separation is the gap double.
// Adding the gap to 4 rounds the stored separation above GEOMETRIC_EPS.
#include "test_framework.h"
#include "kernel.h"
#include "nscad/precision.hpp"
#include "internal/polygon_boolean_internal.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <utility>
#include <vector>

using namespace nscad::kernel;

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

bool same_double(double a, double b) {
    return Point2D{a, 0.0}.exact_equal(Point2D{b, 0.0});
}

bool area_matches(double got, double exact) {
    const double scale = std::max(std::abs(got), std::abs(exact));
    const double ulp = std::nextafter(scale, std::numeric_limits<double>::infinity()) - scale;
    return std::abs(got - exact) <= ulp * 16.0;
}

std::vector<Point2D> swapped(std::vector<Point2D> poly) {
    for (Point2D& v : poly) {
        std::swap(v.x, v.y);
    }
    return poly;
}

bool oracle_sane() {
    const double unit = exact_area({{0.0, 0.0}, {1.0, 0.0}, {1.0, 1.0}, {0.0, 1.0}});
    if (!same_double(unit, 1.0)) {
        return false;
    }
    const double rect = exact_area({{0.0, -6.0}, {10.0, -6.0}, {10.0, 0.0}, {0.0, 0.0}});
    if (!same_double(rect, 60.0)) {
        return false;
    }
    return true;
}

bool one_region(const PolyBoolResult& result, double want) {
    if (result.error != KernelError::None) {
        return false;
    }
    if (result.polygons.size() != std::size_t{1}) {
        return false;
    }
    if (result.shapes.size() != std::size_t{1}) {
        return false;
    }
    if (!result.shapes[0].holes.empty()) {
        return false;
    }
    if (!area_matches(result.total_shape_area(), want)) {
        return false;
    }
    if (!area_matches(exact_area(result.polygons[0]), want)) {
        return false;
    }
    return true;
}

bool two_regions(const PolyBoolResult& result, double want) {
    if (result.error != KernelError::None) {
        return false;
    }
    if (result.polygons.size() != std::size_t{2}) {
        return false;
    }
    if (result.shapes.size() != std::size_t{2}) {
        return false;
    }
    if (!result.shapes[0].holes.empty() || !result.shapes[1].holes.empty()) {
        return false;
    }
    return area_matches(result.total_shape_area(), want);
}

} // namespace

TEST_CASE(Boolean_GapOneUlpBelowEps_OneRegion) {
    // Gap is the predecessor of GEOMETRIC_EPS. Union is one loop.
    // The bridged rectangle runs from y = -4 to y = 2 + gap.
    ASSERT_TRUE(oracle_sane());
    const double gap = std::nextafter(policy::GEOMETRIC_EPS, 0.0);
    const double above = std::nextafter(gap, std::numeric_limits<double>::infinity());
    ASSERT_TRUE(gap < policy::GEOMETRIC_EPS);
    ASSERT_TRUE(!(above < policy::GEOMETRIC_EPS));
    ASSERT_TRUE(above <= policy::GEOMETRIC_EPS);

    const double top = 2.0 + gap;
    const std::vector<Point2D> lower = {{0.0, -4.0}, {4.0, -4.0}, {4.0, 0.0}, {0.0, 0.0}};
    const std::vector<Point2D> upper = {{0.0, gap}, {4.0, gap}, {4.0, top}, {0.0, top}};
    const std::vector<Point2D> bridged = {{0.0, -4.0}, {4.0, -4.0}, {4.0, top}, {0.0, top}};
    const double want = exact_area(bridged);
    ASSERT_TRUE(area_matches(want, 24.0 + 4.0 * gap));

    const auto uni = polygon_boolean(lower, upper, PolygonBoolOp::Union);
    ASSERT_EQ(uni.error, KernelError::None);
    ASSERT_EQ(uni.polygons.size(), std::size_t{1});
    ASSERT_EQ(uni.shapes.size(), std::size_t{1});
    ASSERT_TRUE(uni.shapes[0].holes.empty());
    ASSERT_TRUE(area_matches(uni.total_shape_area(), want));
    ASSERT_TRUE(area_matches(exact_area(uni.polygons[0]), want));
    return true;
}

TEST_CASE(Boolean_BarPenetrationExactlyEps_BothOrientations) {
    // 10 by 6 rectangle. A 3-wide bar penetrates exactly GEOMETRIC_EPS
    // and extends 3 units past the edge. Union is one loop, area 60 + 9.
    // Intersection is empty. Difference is the rectangle, area 60, in
    // both orientations. Xor is not locked: it still carries an
    // orientation-dependent chord.
    ASSERT_TRUE(oracle_sane());
    const double eps = policy::GEOMETRIC_EPS;
    const std::vector<Point2D> rect = {{0.0, -6.0}, {10.0, -6.0}, {10.0, 0.0}, {0.0, 0.0}};
    const std::vector<Point2D> bar = {{2.0, -eps}, {5.0, -eps}, {5.0, 3.0}, {2.0, 3.0}};
    const std::vector<Point2D> outline = {
        {0.0, -6.0}, {10.0, -6.0}, {10.0, 0.0}, {5.0, 0.0},
        {5.0, 3.0}, {2.0, 3.0}, {2.0, 0.0}, {0.0, 0.0}
    };
    const double union_area = exact_area(outline);
    const double rect_area = exact_area(rect);
    ASSERT_TRUE(same_double(union_area, 69.0));
    ASSERT_TRUE(same_double(rect_area, 60.0));

    const std::vector<Point2D> subjects[] = {rect, swapped(rect)};
    const std::vector<Point2D> clips[] = {bar, swapped(bar)};
    for (std::size_t orient = 0; orient < 2; ++orient) {
        const auto uni = polygon_boolean(subjects[orient], clips[orient], PolygonBoolOp::Union);
        ASSERT_EQ(uni.error, KernelError::None);
        ASSERT_EQ(uni.polygons.size(), std::size_t{1});
        ASSERT_EQ(uni.shapes.size(), std::size_t{1});
        ASSERT_TRUE(uni.shapes[0].holes.empty());
        ASSERT_TRUE(area_matches(uni.total_shape_area(), union_area));
        ASSERT_TRUE(area_matches(exact_area(uni.polygons[0]), union_area));

        const auto inter = polygon_boolean(subjects[orient], clips[orient], PolygonBoolOp::Intersection);
        ASSERT_EQ(inter.error, KernelError::None);
        ASSERT_TRUE(inter.empty());

        const auto diff = polygon_boolean(subjects[orient], clips[orient], PolygonBoolOp::Difference);
        ASSERT_EQ(diff.error, KernelError::None);
        ASSERT_EQ(diff.polygons.size(), std::size_t{1});
        ASSERT_EQ(diff.shapes.size(), std::size_t{1});
        ASSERT_TRUE(diff.shapes[0].holes.empty());
        ASSERT_TRUE(area_matches(diff.total_shape_area(), rect_area));
        ASSERT_TRUE(area_matches(exact_area(diff.polygons[0]), rect_area));
        ASSERT_TRUE(same_double(exact_area(diff.polygons[0]), 60.0));
    }
    return true;
}

TEST_CASE(Boolean_FullWidthSliverExactlyEps_OrientationsAgree) {
    // Full-width overlap of height exactly GEOMETRIC_EPS. The clip
    // continues 4 units past the shared edge. Union and xor are one
    // loop of area 96 (the 8 by 12 silhouette) in both orientations.
    // Intersection is None and empty. Difference is not locked: it
    // still carries an orientation-dependent chord.
    ASSERT_TRUE(oracle_sane());
    const double eps = policy::GEOMETRIC_EPS;
    const std::vector<Point2D> subject = {{0.0, -8.0}, {8.0, -8.0}, {8.0, 0.0}, {0.0, 0.0}};
    const std::vector<Point2D> clip = {{0.0, -eps}, {8.0, -eps}, {8.0, 4.0}, {0.0, 4.0}};
    const std::vector<Point2D> outline = {{0.0, -8.0}, {8.0, -8.0}, {8.0, 4.0}, {0.0, 4.0}};
    const double silhouette = exact_area(outline);
    ASSERT_TRUE(same_double(silhouette, 96.0));
    const std::vector<Point2D> subjects[] = {subject, swapped(subject)};
    const std::vector<Point2D> clips[] = {clip, swapped(clip)};
    for (std::size_t orient = 0; orient < 2; ++orient) {
        const auto uni = polygon_boolean(subjects[orient], clips[orient], PolygonBoolOp::Union);
        ASSERT_EQ(uni.error, KernelError::None);
        ASSERT_EQ(uni.polygons.size(), std::size_t{1});
        ASSERT_EQ(uni.shapes.size(), std::size_t{1});
        ASSERT_TRUE(uni.shapes[0].holes.empty());
        ASSERT_TRUE(area_matches(uni.total_shape_area(), silhouette));
        ASSERT_TRUE(same_double(exact_area(uni.polygons[0]), silhouette));

        const auto inter = polygon_boolean(subjects[orient], clips[orient], PolygonBoolOp::Intersection);
        ASSERT_EQ(inter.error, KernelError::None);
        ASSERT_TRUE(inter.empty());

        const auto xored = polygon_boolean(subjects[orient], clips[orient], PolygonBoolOp::Xor);
        ASSERT_EQ(xored.error, KernelError::None);
        ASSERT_EQ(xored.polygons.size(), std::size_t{1});
        ASSERT_EQ(xored.shapes.size(), std::size_t{1});
        ASSERT_TRUE(xored.shapes[0].holes.empty());
        ASSERT_TRUE(area_matches(xored.total_shape_area(), silhouette));
        ASSERT_TRUE(same_double(exact_area(xored.polygons[0]), silhouette));
    }
    return true;
}

TEST_CASE(Boolean_TouchExactlyEps_OneRegion) {
    // Two squares separated by exactly GEOMETRIC_EPS. The closed rule
    // treats that gap as the same place, so the union is one loop.
    // The bridged rectangle runs from y = -4 to y = 2 + eps, area
    // 24 + 4*eps. Both orientations.
    ASSERT_TRUE(oracle_sane());
    const double gap = policy::GEOMETRIC_EPS;
    const double top = 2.0 + gap;
    const std::vector<Point2D> lower = {{0.0, -4.0}, {4.0, -4.0}, {4.0, 0.0}, {0.0, 0.0}};
    const std::vector<Point2D> upper = {{0.0, gap}, {4.0, gap}, {4.0, top}, {0.0, top}};
    const std::vector<Point2D> bridged = {{0.0, -4.0}, {4.0, -4.0}, {4.0, top}, {0.0, top}};
    const double want = exact_area(bridged);
    ASSERT_TRUE(area_matches(want, 24.0 + 4.0 * gap));

    const std::vector<Point2D> subjects[] = {lower, swapped(lower)};
    const std::vector<Point2D> clips[] = {upper, swapped(upper)};
    for (std::size_t orient = 0; orient < 2; ++orient) {
        const auto uni = polygon_boolean(subjects[orient], clips[orient], PolygonBoolOp::Union);
        ASSERT_EQ(uni.error, KernelError::None);
        ASSERT_EQ(uni.polygons.size(), std::size_t{1});
        ASSERT_EQ(uni.shapes.size(), std::size_t{1});
        ASSERT_TRUE(uni.shapes[0].holes.empty());
        ASSERT_TRUE(area_matches(uni.total_shape_area(), want));
        ASSERT_TRUE(area_matches(exact_area(uni.polygons[0]), want));
    }
    return true;
}

TEST_CASE(Boolean_LOverlapOneAndHalfEps_BothOrientations) {
    // Width 4, height 1.5*GEOMETRIC_EPS. The overlap is a strip no thicker
    // than GEOMETRIC_EPS along its boundary, so the intersection is empty.
    // Union is the silhouette, area 24. Difference drops the strip.
    // Xor is that difference plus the rectangle below the shared edge.
    // Both orientations.
    ASSERT_TRUE(oracle_sane());
    const double h = 1.5 * policy::GEOMETRIC_EPS;
    const std::vector<Point2D> shape = {
        {0.0, 0.0}, {6.0, 0.0}, {6.0, 2.0}, {2.0, 2.0}, {2.0, 6.0}, {0.0, 6.0}
    };
    const std::vector<Point2D> band = {{1.0, -1.0}, {5.0, -1.0}, {5.0, h}, {1.0, h}};
    const std::vector<Point2D> silhouette = {
        {0.0, 0.0}, {1.0, 0.0}, {1.0, -1.0}, {5.0, -1.0}, {5.0, 0.0},
        {6.0, 0.0}, {6.0, 2.0}, {2.0, 2.0}, {2.0, 6.0}, {0.0, 6.0}
    };
    const std::vector<Point2D> notched = {
        {0.0, 0.0}, {1.0, 0.0}, {1.0, h}, {5.0, h}, {5.0, 0.0},
        {6.0, 0.0}, {6.0, 2.0}, {2.0, 2.0}, {2.0, 6.0}, {0.0, 6.0}
    };
    const std::vector<Point2D> below = {{1.0, -1.0}, {5.0, -1.0}, {5.0, 0.0}, {1.0, 0.0}};
    const double union_area = exact_area(silhouette);
    const double diff_area = exact_area(notched);
    const double xor_area = exact_area(notched) + exact_area(below);
    ASSERT_TRUE(area_matches(union_area, 24.0));
    ASSERT_TRUE(area_matches(diff_area, 20.0 - 4.0 * h));
    ASSERT_TRUE(area_matches(xor_area, union_area - 4.0 * h));

    const std::vector<Point2D> subjects[] = {shape, swapped(shape)};
    const std::vector<Point2D> clips[] = {band, swapped(band)};
    for (std::size_t orient = 0; orient < 2; ++orient) {
        const auto uni = polygon_boolean(subjects[orient], clips[orient], PolygonBoolOp::Union);
        ASSERT_TRUE(one_region(uni, union_area));

        const auto inter = polygon_boolean(subjects[orient], clips[orient], PolygonBoolOp::Intersection);
        ASSERT_EQ(inter.error, KernelError::None);
        ASSERT_TRUE(inter.empty());

        const auto diff = polygon_boolean(subjects[orient], clips[orient], PolygonBoolOp::Difference);
        ASSERT_TRUE(one_region(diff, diff_area));

        const auto xored = polygon_boolean(subjects[orient], clips[orient], PolygonBoolOp::Xor);
        ASSERT_TRUE(two_regions(xored, xor_area));
    }
    return true;
}

TEST_CASE(Boolean_LEdgeLeavesBand_BothOrientations) {
    // The closing edge runs from (5, 1.5*GEOMETRIC_EPS) to (1, 0). One end
    // lies on the other operand and the other end has left the band. Every
    // operation closes, in both orientations. Intersection is empty: the
    // overlap is a triangle no thicker than GEOMETRIC_EPS along its boundary.
    // Union is the silhouette, area 24. Difference cuts the triangle.
    // Xor is that difference plus the rectangle below the shared edge.
    ASSERT_TRUE(oracle_sane());
    const double h = 1.5 * policy::GEOMETRIC_EPS;
    const std::vector<Point2D> shape = {
        {0.0, 0.0}, {6.0, 0.0}, {6.0, 2.0}, {2.0, 2.0}, {2.0, 6.0}, {0.0, 6.0}
    };
    const std::vector<Point2D> band = {{1.0, -1.0}, {5.0, -1.0}, {5.0, h}, {1.0, 0.0}};
    const std::vector<Point2D> silhouette = {
        {0.0, 0.0}, {1.0, 0.0}, {1.0, -1.0}, {5.0, -1.0}, {5.0, 0.0},
        {6.0, 0.0}, {6.0, 2.0}, {2.0, 2.0}, {2.0, 6.0}, {0.0, 6.0}
    };
    const std::vector<Point2D> notched = {
        {0.0, 0.0}, {1.0, 0.0}, {5.0, h}, {5.0, 0.0},
        {6.0, 0.0}, {6.0, 2.0}, {2.0, 2.0}, {2.0, 6.0}, {0.0, 6.0}
    };
    const std::vector<Point2D> below = {{1.0, -1.0}, {5.0, -1.0}, {5.0, 0.0}, {1.0, 0.0}};
    const double union_area = exact_area(silhouette);
    const double diff_area = exact_area(notched);
    const double xor_area = exact_area(notched) + exact_area(below);
    const double cut = exact_area({{1.0, 0.0}, {5.0, 0.0}, {5.0, h}});
    ASSERT_TRUE(area_matches(union_area, 24.0));
    ASSERT_TRUE(area_matches(diff_area, 20.0 - cut));
    ASSERT_TRUE(area_matches(xor_area, union_area - cut));

    const std::vector<Point2D> subjects[] = {shape, swapped(shape)};
    const std::vector<Point2D> clips[] = {band, swapped(band)};
    for (std::size_t orient = 0; orient < 2; ++orient) {
        const auto uni = polygon_boolean(subjects[orient], clips[orient], PolygonBoolOp::Union);
        ASSERT_TRUE(one_region(uni, union_area));

        const auto inter = polygon_boolean(subjects[orient], clips[orient], PolygonBoolOp::Intersection);
        ASSERT_EQ(inter.error, KernelError::None);
        ASSERT_TRUE(inter.empty());

        const auto diff = polygon_boolean(subjects[orient], clips[orient], PolygonBoolOp::Difference);
        ASSERT_TRUE(one_region(diff, diff_area));

        const auto xored = polygon_boolean(subjects[orient], clips[orient], PolygonBoolOp::Xor);
        ASSERT_TRUE(two_regions(xored, xor_area));
    }
    return true;
}

TEST_CASE(Boolean_LOverlapTwoEps_BothOrientations) {
    // Width 4, height 2*GEOMETRIC_EPS. Same contract as the concave
    // orthogonal overlap of that height: intersection empty, difference
    // 20 - 8*GEOMETRIC_EPS, xor 24 - 8*GEOMETRIC_EPS as two regions.
    // Union is the silhouette, area 24. Both orientations.
    ASSERT_TRUE(oracle_sane());
    const double h = 2.0 * policy::GEOMETRIC_EPS;
    const std::vector<Point2D> shape = {
        {0.0, 0.0}, {6.0, 0.0}, {6.0, 2.0}, {2.0, 2.0}, {2.0, 6.0}, {0.0, 6.0}
    };
    const std::vector<Point2D> band = {{1.0, -1.0}, {5.0, -1.0}, {5.0, h}, {1.0, h}};
    const std::vector<Point2D> silhouette = {
        {0.0, 0.0}, {1.0, 0.0}, {1.0, -1.0}, {5.0, -1.0}, {5.0, 0.0},
        {6.0, 0.0}, {6.0, 2.0}, {2.0, 2.0}, {2.0, 6.0}, {0.0, 6.0}
    };
    const std::vector<Point2D> notched = {
        {0.0, 0.0}, {1.0, 0.0}, {1.0, h}, {5.0, h}, {5.0, 0.0},
        {6.0, 0.0}, {6.0, 2.0}, {2.0, 2.0}, {2.0, 6.0}, {0.0, 6.0}
    };
    const std::vector<Point2D> below = {{1.0, -1.0}, {5.0, -1.0}, {5.0, 0.0}, {1.0, 0.0}};
    const double union_area = exact_area(silhouette);
    const double diff_area = exact_area(notched);
    const double xor_area = exact_area(notched) + exact_area(below);
    ASSERT_TRUE(area_matches(union_area, 24.0));
    ASSERT_TRUE(area_matches(diff_area, 20.0 - 4.0 * h));
    ASSERT_TRUE(area_matches(xor_area, 24.0 - 4.0 * h));

    const std::vector<Point2D> subjects[] = {shape, swapped(shape)};
    const std::vector<Point2D> clips[] = {band, swapped(band)};
    for (std::size_t orient = 0; orient < 2; ++orient) {
        const auto uni = polygon_boolean(subjects[orient], clips[orient], PolygonBoolOp::Union);
        ASSERT_TRUE(one_region(uni, union_area));

        const auto inter = polygon_boolean(subjects[orient], clips[orient], PolygonBoolOp::Intersection);
        ASSERT_EQ(inter.error, KernelError::None);
        ASSERT_TRUE(inter.empty());

        const auto diff = polygon_boolean(subjects[orient], clips[orient], PolygonBoolOp::Difference);
        ASSERT_TRUE(one_region(diff, diff_area));

        const auto xored = polygon_boolean(subjects[orient], clips[orient], PolygonBoolOp::Xor);
        ASSERT_TRUE(two_regions(xored, xor_area));
    }
    return true;
}

TEST_CASE(ChainLoops_StartExactlyEps_OneLoop) {
    // The next edge starts exactly GEOMETRIC_EPS above the current
    // vertex, on an axis. 0 and GEOMETRIC_EPS are the stored doubles,
    // and sqrt of that square compares equal to GEOMETRIC_EPS: not
    // strictly below, and not above. One closed loop.
    const double eps = policy::GEOMETRIC_EPS;
    const double d = (Point2D{1.0, eps} - Point2D{1.0, 0.0}).length();
    ASSERT_TRUE(!(d < eps));
    ASSERT_TRUE(d <= eps);

    std::vector<internal::Edge> edges = {
        {{0.0, 0.0}, {1.0, 0.0}},
        {{1.0, eps}, {1.0, 1.0}},
        {{1.0, 1.0}, {0.0, 1.0}},
        {{0.0, 1.0}, {0.0, 0.0}}
    };
    bool closed = false;
    const auto loops = internal::chain_loops(edges, &closed);
    ASSERT_TRUE(closed);
    ASSERT_EQ(loops.size(), std::size_t{1});
    ASSERT_TRUE(loops[0].size() >= 3);
    return true;
}

namespace {

double ring_area(const std::vector<Point2D>& pts) {
    double twice = 0.0;
    for (std::size_t i = 0; i < pts.size(); ++i) {
        const Point2D& a = pts[i];
        const Point2D& b = pts[(i + 1) % pts.size()];
        twice += a.x * b.y - a.y * b.x;
    }
    return 0.5 * std::abs(twice);
}

double ring_perimeter(const std::vector<Point2D>& pts) {
    double sum = 0.0;
    for (std::size_t i = 0; i < pts.size(); ++i) {
        sum += (pts[(i + 1) % pts.size()] - pts[i]).length();
    }
    return sum;
}

} // namespace

TEST_CASE(Boolean_CornerClusterSliver_OneShape) {
    // Corner cluster (blind sweep repro). The tip of B lies 1e-6 inside
    // the top right corner of A in both axes. Snapping the corner of A
    // onto an edge of B tilts the top edge of A, the tip of B becomes a
    // member of that edge, and the boundary is routed through a crossing
    // 9.87e-7 away: the union enclosed a void no wider than
    // GEOMETRIC_EPS, pinched between A and B. Collapsing the tip then
    // returned two shapes sharing an edge. A void no wider than
    // GEOMETRIC_EPS is the same place as its boundary (a gap of exactly
    // GEOMETRIC_EPS is one region, Boolean_TouchExactlyEps_OneRegion), so
    // Union and Xor are one shape, and the overlap is empty. At 9.99e7 the
    // tip rounds onto the corner and the two parts touch at one vertex.
    const std::vector<Point2D> a0 = {{0.0, 0.0}, {2.53125, 0.0}, {2.53125, 2.703125}, {0.0, 2.703125}};
    const std::vector<Point2D> b0 = {
        {2.5312489999999999, 2.7031239999999999}, {3.765625, 3.90625}, {2.078125, 3.796875}};
    const double want_union = ring_area(a0) + ring_area(b0);
    const double tol = policy::GEOMETRIC_EPS * (ring_perimeter(a0) + ring_perimeter(b0));
    for (const double t : {0.0, 1e6, 9.99e7}) {
        std::vector<Point2D> a = a0;
        std::vector<Point2D> b = b0;
        for (Point2D& p : a) {
            p.x += t;
            p.y += t;
        }
        for (Point2D& p : b) {
            p.x += t;
            p.y += t;
        }
        for (const PolygonBoolOp op : {PolygonBoolOp::Union, PolygonBoolOp::Xor}) {
            const auto res = polygon_boolean(a, b, op);
            ASSERT_EQ(res.error, KernelError::None);
            ASSERT_TRUE(std::abs(res.total_shape_area() - want_union) <= tol);
            for (const auto& shape : res.shapes) {
                ASSERT_TRUE(shape.holes.empty());
                ASSERT_EQ(shape.outer.validate(), KernelError::None);
            }
            if (t < 1e7) {
                ASSERT_EQ(res.shapes.size(), std::size_t{1});
            } else {
                // Two parts: at most one vertex of the second part lies on
                // the boundary of the first, so they share no edge.
                ASSERT_TRUE(res.shapes.size() <= std::size_t{2});
                if (res.shapes.size() == std::size_t{2}) {
                    const auto& first = res.shapes[0].outer;
                    std::size_t on_first = 0;
                    for (const Point2D& p : res.shapes[1].outer.vertices) {
                        for (std::size_t i = 0; i < first.size(); ++i) {
                            if (internal::coincident(p, first[i], first[(i + 1) % first.size()])) {
                                ++on_first;
                                break;
                            }
                        }
                    }
                    ASSERT_TRUE(on_first <= std::size_t{1});
                }
            }
        }
        const auto inter = polygon_boolean(a, b, PolygonBoolOp::Intersection);
        ASSERT_EQ(inter.error, KernelError::None);
        ASSERT_TRUE(inter.shapes.empty());
        const auto diff = polygon_boolean(a, b, PolygonBoolOp::Difference);
        ASSERT_EQ(diff.error, KernelError::None);
        ASSERT_EQ(diff.shapes.size(), std::size_t{1});
        ASSERT_TRUE(std::abs(diff.total_shape_area() - ring_area(a0)) <= tol);
    }
    return true;
}

TEST_CASE(Boolean_VertexChain_DoesNotMergeTransitively) {
    // Offset construction repro, reduced. B is a slab 3e-6 wide on the
    // right edge of A. Its top edge carries vertices 0.8e-6, 0.8e-6 and
    // 0.8e-6 apart, the last one 0.6e-6 from the corner (10, 10) of A:
    // each is within GEOMETRIC_EPS of the next, but the far corner of B
    // is 3e-6 from the corner of A. Merging coincident vertices
    // transitively moved that corner by 3e-6 onto (10, 10) and the union
    // lost half of the slab (a slanted edge down to (10, 0)). A vertex
    // joins the nearest node whose coordinates are within GEOMETRIC_EPS,
    // so no vertex moves by more than that and the union is the
    // rectangle 10.000003 x 10.
    const std::vector<Point2D> a0 = {{0.0, 0.0}, {10.0, 0.0}, {10.0, 10.0}, {0.0, 10.0}};
    const std::vector<Point2D> b0 = {{10.0, 0.0},       {10.000003, 0.0},  {10.000003, 10.0},
                                     {10.0000022, 10.0}, {10.0000014, 10.0}, {10.0000006, 10.0},
                                     {10.0, 10.0}};
    const double want = 10.000003 * 10.0;
    for (const double t : {0.0, 1e6, 9.99e7}) {
        std::vector<Point2D> a = a0;
        std::vector<Point2D> b = b0;
        for (Point2D& p : a) {
            p.x += t;
            p.y += t;
        }
        for (Point2D& p : b) {
            p.x += t;
            p.y += t;
        }
        ASSERT_EQ(Polygon2D(b).validate(), KernelError::None);
        const auto res = polygon_boolean(a, b, PolygonBoolOp::Union);
        ASSERT_EQ(res.error, KernelError::None);
        ASSERT_EQ(res.shapes.size(), std::size_t{1});
        ASSERT_TRUE(res.shapes[0].holes.empty());
        ASSERT_TRUE(std::abs(res.total_shape_area() - want) <= 1e-7);
        // Every output vertex is within GEOMETRIC_EPS of an input vertex,
        // and the far corner of the slab is kept.
        bool far_corner = false;
        for (const Point2D& v : res.shapes[0].outer.vertices) {
            double best = 1e300;
            for (const Point2D& p : a) best = std::min(best, (v - p).length());
            for (const Point2D& p : b) best = std::min(best, (v - p).length());
            ASSERT_TRUE(best <= policy::GEOMETRIC_EPS);
            if ((v - b[2]).length() <= policy::GEOMETRIC_EPS) far_corner = true;
        }
        ASSERT_TRUE(far_corner);
    }
    return true;
}

namespace {

std::vector<Point2D> shifted(std::vector<Point2D> pts, double t) {
    for (Point2D& p : pts) {
        p.x += t;
        p.y += t;
    }
    return pts;
}

// Every output vertex of a result, sorted lexicographically.
std::vector<Point2D> sorted_vertices(const PolyBoolResult& res) {
    std::vector<Point2D> out;
    for (const auto& loop : res.polygons) {
        out.insert(out.end(), loop.begin(), loop.end());
    }
    std::sort(out.begin(), out.end(), [](const Point2D& a, const Point2D& b) {
        return a.x < b.x || (!(b.x < a.x) && a.y < b.y);
    });
    return out;
}

bool same_points(const std::vector<Point2D>& a, const std::vector<Point2D>& b) {
    if (a.size() != b.size()) {
        return false;
    }
    for (std::size_t i = 0; i < a.size(); ++i) {
        if (!a[i].exact_equal(b[i])) {
            return false;
        }
    }
    return true;
}

// The result of every operation is the same set of output vertices, shape
// count, loop count and area (within 1e-9) whatever vertex each ring
// starts at, its direction, and (Union, Intersection, Xor) the operand
// order.
bool expect_order_independent(const std::vector<Point2D>& a0, const std::vector<Point2D>& b0,
                              std::size_t ra, std::size_t rb) {
    for (const double t : {0.0, 1e6, 9.99e7}) {
        const std::vector<Point2D> a = shifted(a0, t);
        const std::vector<Point2D> b = shifted(b0, t);
        for (int op = 0; op < 4; ++op) {
            const PolygonBoolOp kind = static_cast<PolygonBoolOp>(op);
            const PolyBoolResult ref = polygon_boolean(a, b, kind);
            if (ref.error != KernelError::None) {
                return false;
            }
            const std::vector<Point2D> ref_pts = sorted_vertices(ref);
            for (int variant = 1; variant < 6; ++variant) {
                std::vector<Point2D> va = a;
                std::vector<Point2D> vb = b;
                if (variant == 1 || variant == 3) {
                    std::rotate(va.begin(), va.begin() + static_cast<std::ptrdiff_t>(ra), va.end());
                }
                if (variant == 2 || variant == 3) {
                    std::rotate(vb.begin(), vb.begin() + static_cast<std::ptrdiff_t>(rb), vb.end());
                }
                if (variant == 3) {
                    std::reverse(va.begin(), va.end());
                }
                if (variant == 4) {
                    std::reverse(vb.begin(), vb.end());
                }
                if (variant == 5) {
                    if (kind == PolygonBoolOp::Difference) {
                        continue;
                    }
                    std::swap(va, vb);
                }
                const PolyBoolResult res = polygon_boolean(va, vb, kind);
                if (res.error != KernelError::None || res.shapes.size() != ref.shapes.size() ||
                    res.polygons.size() != ref.polygons.size() ||
                    !(std::abs(res.total_shape_area() - ref.total_shape_area()) <= 1e-9) ||
                    !same_points(sorted_vertices(res), ref_pts)) {
                    return false;
                }
            }
        }
    }
    return true;
}

} // namespace

TEST_CASE(Boolean_StartDirectionOperandOrder_SameResult) {
    // Blind-verifier repros of order dependence. Two squares whose corners
    // are 1.41e-6 apart, each corner within GEOMETRIC_EPS of the other
    // square's edges: Union gave 2 shapes from one start vertex and 1 from
    // another. A tooth shape with a sliver clip whose ends lie within
    // GEOMETRIC_EPS of a tooth vertex: Union gave 1 shape for (A, B) and 2
    // for (B, A). Nodes are now formed in one pass from lexicographic order
    // and crossings from a canonical order of their four ends, so the
    // output does not depend on any of these orders.
    const std::vector<Point2D> sq_a = {{0.0, 0.0}, {0.75, 0.0}, {0.75, 0.75}, {0.0, 0.75}};
    const std::vector<Point2D> sq_b = {{0.74999899999999997, 0.74999899999999997},
                                       {1.8749989999999999, 0.74999899999999997},
                                       {1.8749989999999999, 2.7499989999999999},
                                       {0.74999899999999997, 2.7499989999999999}};
    ASSERT_TRUE(expect_order_independent(sq_a, sq_b, 1 + (275 * 7919) % 3, 1 + (275 * 104729) % 3));
    const std::vector<Point2D> tooth = {
        {0.0, 0.0},
        {-1.3907681797643143, 9.9028159565931073},
        {-5.351894562401557, 9.3465086846873824},
        {-4.9346641084722629, 6.3756638977094493},
        {-4.439523310642608, 6.4452023066976647},
        {-3.1710882065954458, 4.6037168416684864},
        {-2.4589601193239861, 6.723355942650528},
        {-1.9638193214943307, 6.7928943516387434},
        {-1.4075120495886049, 2.831767969001501},
        {-1.9026528474182602, 2.7622295600132851},
        {-3.1710879514654224, 4.6037150250424634},
        {-3.8832160387368817, 2.4840759240604222},
        {-4.3783568365665371, 2.4145375150722064},
        {-3.9611263826372429, -0.55630727190572571}};
    const std::vector<Point2D> sliver = {{-3.1710879845196125, 4.6037154577288923},
                                         {-1.3752529765297714, 4.8559260448640966},
                                         {-3.1710881610679, 4.6037176291565816},
                                         {-4.3594259938216071, 4.4368237517837574}};
    ASSERT_TRUE(expect_order_independent(tooth, sliver, 1 + (63 * 7919) % 13, 1 + (63 * 104729) % 3));
    return true;
}

TEST_CASE(Boolean_VertexMoveBound_TwoSnapsDoNotAddUp) {
    // A's vertex V = (-0.95e-6, 0) and B's tip c = (0, 0.9e-6) are
    // 1.309e-6 apart; c is within GEOMETRIC_EPS of A's edge V-(10, 0) and
    // V of B's edges. Merging, then moving onto an edge, then merging
    // again moved c onto V (1.309e-6) in Union and Xor. Every move is now
    // checked against the input position: V and c are one node within
    // GEOMETRIC_EPS of both, (0, 0). Difference keeps V where the result
    // turns; Intersection is empty (the shapes only touch).
    const std::vector<Point2D> a0 = {{-0.95e-6, 0.0}, {-5.0, -5.0}, {10.0, -5.0}, {10.0, 0.0}};
    const std::vector<Point2D> b0 = {{0.0, 0.9e-6}, {3.0, 4.0}, {-3.0, 4.0}};
    const auto nearest = [](const PolyBoolResult& res, const Point2D& in) {
        double best = 1e300;
        for (const auto& loop : res.polygons) {
            for (const Point2D& v : loop) {
                best = std::min(best, (v - in).length());
            }
        }
        return best;
    };
    for (const double t : {0.0, 1e6, 9.99e7}) {
        const std::vector<Point2D> a = shifted(a0, t);
        const std::vector<Point2D> b = shifted(b0, t);
        for (const PolygonBoolOp op : {PolygonBoolOp::Union, PolygonBoolOp::Xor}) {
            const PolyBoolResult res = polygon_boolean(a, b, op);
            ASSERT_EQ(res.error, KernelError::None);
            ASSERT_EQ(res.polygons.size(), std::size_t{2});
            ASSERT_TRUE(nearest(res, a[0]) <= policy::GEOMETRIC_EPS);
            ASSERT_TRUE(nearest(res, b[0]) <= policy::GEOMETRIC_EPS);
        }
        const PolyBoolResult diff = polygon_boolean(a, b, PolygonBoolOp::Difference);
        ASSERT_EQ(diff.error, KernelError::None);
        ASSERT_EQ(diff.polygons.size(), std::size_t{1});
        ASSERT_TRUE(nearest(diff, a[0]) <= policy::GEOMETRIC_EPS);
        const PolyBoolResult inter = polygon_boolean(a, b, PolygonBoolOp::Intersection);
        ASSERT_EQ(inter.error, KernelError::None);
        ASSERT_TRUE(inter.empty());
    }
    return true;
}

TEST_CASE(Boolean_RoutedThroughVertex_NoPhantomCrossing) {
    // Offset construction step (neck sweep 553, d = 0.7, limit 1). A's
    // corner V = (-6.13887777, 1.84441990) is within GEOMETRIC_EPS of B's
    // edge, but moving it onto that edge would move it a hair more than
    // GEOMETRIC_EPS (rounding), so B's edge is routed through V instead.
    // The crossing of B's straight edge with A's next edge lay 1.0000e-6
    // from V, became a second node on A's previous edge too, folded A
    // there and left an unclosed trace (BooleanTopologyError for every
    // operation). Crossings are now taken between routed pieces; pieces
    // that share V do not cross. Every operation closes and matches the
    // exact areas (shapely) within 2*GEOMETRIC_EPS times the perimeter.
    const std::vector<Point2D> a0 = {
        {-6.4699276666772478, 1.2276481671636659},  {-4.9968365742253464, 0.4369720963458727},
        {-5.2732032512843832, -0.077920544587503138}, {-1.2118773421880193, -2.2578218613281478},
        {-0.33104942030501994, -0.61677084992378672}, {-3.7756044794775967, 1.2320810465118375},
        {-3.8550915704698663, 1.0839904060748269},  {-4.4103118300777693, 0.91661866766478295},
        {-6.1388777734444844, 1.8444198981886668}};
    const std::vector<Point2D> b0 = {
        {-6.4699276666772478, 1.2276481671636659}, {-4.9968365742253464, 0.4369720963458727},
        {-4.3800657243015593, 0.10592267604085293}, {-4.2429405645954699, 0.36139752695566635},
        {-4.4103123030055134, 0.91661778656356896}, {-6.3943530972870413, 1.9815441767935429}};
    const double want[4] = {9.536140641030777, 1.5762417911256326, 7.858416527123732,
                            7.959898849905141};
    const double tol = 2.0 * policy::GEOMETRIC_EPS * 22.3;
    for (const double t : {0.0, 1e6, 9.99e7}) {
        const std::vector<Point2D> a = shifted(a0, t);
        const std::vector<Point2D> b = shifted(b0, t);
        for (int op = 0; op < 4; ++op) {
            const PolyBoolResult res = polygon_boolean(a, b, static_cast<PolygonBoolOp>(op));
            ASSERT_EQ(res.error, KernelError::None);
            ASSERT_TRUE(std::abs(res.total_shape_area() - want[op]) <= tol);
        }
        const PolyBoolResult back = polygon_boolean(b, a, PolygonBoolOp::Difference);
        ASSERT_EQ(back.error, KernelError::None);
        ASSERT_TRUE(std::abs(back.total_shape_area() - 0.10148232278140844) <= tol);
    }
    return true;
}

namespace {

Term neg_term(Term t) {
    if (!t.mag.limbs.empty()) {
        t.mag.neg = !t.mag.neg;
    }
    return t;
}

Term sub_term(const Term& a, const Term& b) {
    return add_term(a, neg_term(b));
}

int cmp_term(const Term& a, const Term& b) {
    const Term d = sub_term(a, b);
    if (d.mag.limbs.empty()) {
        return 0;
    }
    return d.mag.neg ? -1 : 1;
}

bool term_in_unit_ratio(const Term& num, const Term& den) {
    const Term zero;
    if (den.mag.neg) {
        return cmp_term(den, num) <= 0 && cmp_term(num, zero) <= 0;
    }
    return cmp_term(zero, num) <= 0 && cmp_term(num, den) <= 0;
}

bool within_eps_of_point(const Point2D& p, const Point2D& q) {
    const Term dx = sub_term(from_double(p.x), from_double(q.x));
    const Term dy = sub_term(from_double(p.y), from_double(q.y));
    const Term dist_sq = add_term(mul_term(dx, dx), mul_term(dy, dy));
    const Term eps = from_double(policy::GEOMETRIC_EPS);
    return cmp_term(dist_sq, mul_term(eps, eps)) <= 0;
}

bool within_eps_of_exact_crossing(const Point2D& p, const Point2D& a1, const Point2D& a2,
                                  const Point2D& b1, const Point2D& b2) {
    const Term a1x = from_double(a1.x);
    const Term a1y = from_double(a1.y);
    const Term da_x = sub_term(from_double(a2.x), a1x);
    const Term da_y = sub_term(from_double(a2.y), a1y);
    const Term db_x = sub_term(from_double(b2.x), from_double(b1.x));
    const Term db_y = sub_term(from_double(b2.y), from_double(b1.y));
    const Term den = sub_term(mul_term(da_x, db_y), mul_term(da_y, db_x));
    if (den.mag.limbs.empty()) {
        return false;
    }
    const Term dp_x = sub_term(from_double(b1.x), a1x);
    const Term dp_y = sub_term(from_double(b1.y), a1y);
    const Term num_a = sub_term(mul_term(dp_x, db_y), mul_term(dp_y, db_x));
    const Term num_b = sub_term(mul_term(dp_x, da_y), mul_term(dp_y, da_x));
    if (!term_in_unit_ratio(num_a, den) || !term_in_unit_ratio(num_b, den)) {
        return false;
    }
    const Term px_ax = sub_term(from_double(p.x), a1x);
    const Term py_ay = sub_term(from_double(p.y), a1y);
    const Term dx_den = sub_term(mul_term(px_ax, den), mul_term(da_x, num_a));
    const Term dy_den = sub_term(mul_term(py_ay, den), mul_term(da_y, num_a));
    const Term lhs = add_term(mul_term(dx_den, dx_den), mul_term(dy_den, dy_den));
    const Term eps_den = mul_term(from_double(policy::GEOMETRIC_EPS), den);
    return cmp_term(lhs, mul_term(eps_den, eps_den)) <= 0;
}

bool vertex_within_eps_of_input_or_crossing(const Point2D& v,
                                            const std::vector<Point2D>& a,
                                            const std::vector<Point2D>& b) {
    for (const Point2D& p : a) {
        if (within_eps_of_point(v, p)) {
            return true;
        }
    }
    for (const Point2D& p : b) {
        if (within_eps_of_point(v, p)) {
            return true;
        }
    }
    for (std::size_t i = 0; i < a.size(); ++i) {
        const Point2D& a1 = a[i];
        const Point2D& a2 = a[(i + 1) % a.size()];
        for (std::size_t j = 0; j < b.size(); ++j) {
            if (within_eps_of_exact_crossing(v, a1, a2, b[j], b[(j + 1) % b.size()])) {
                return true;
            }
        }
    }
    return false;
}

} // namespace

TEST_CASE(Boolean_ShallowAngleStrip_VertexMoveBound) {
    // Thin strip rotated ~1e-3 rad crossing an edge of A at a shallow
    // angle with a vertex of A within GEOMETRIC_EPS of a strip edge.
    // Crossings computed from moved piece endpoints land ~move/sin(angle)
    // away (~2.45e-4 and ~9.80e-4). Using the input-edge crossing keeps
    // every output vertex within GEOMETRIC_EPS of an input vertex or an
    // exact input crossing across all 4 ops and shifts up to 9.99e7.
    const std::vector<Point2D> repro1_a = {
        {0.0, 0.0}, {2.0, 0.0}, {2.0, 0.25}, {1.5, 0.25}, {1.5, 0.625},
        {1.0, 0.625}, {1.0, 1.0}, {0.5, 1.0}, {0.0, 1.0}};
    const std::vector<Point2D> repro1_b = {
        {0.1245001875833177, 0.99962475006252083},
        {1.8744993125833906, 1.0013747497708541},
        {1.8744993025833923, 1.0013847497658543},
        {0.12450017758331937, 0.99963475005752089}};

    // repros/case_6019668.txt
    const std::vector<Point2D> repro2_a = {
        {0.0, 0.0}, {1.5, 0.0}, {1.5, 1.625}, {1.0, 1.625},
        {1.0, 0.5}, {0.5, 0.5}, {0.5, 3.0}, {0.0, 3.0}};
    const std::vector<Point2D> repro2_b = {
        {-0.12499967850002755, 0.49936600010866672},
        {1.1249996965000246, 0.50061599990033334},
        {1.1249996865000262, 0.5006259998953333},
        {-0.12499968850002588, 0.49937600010366673}};

    const std::vector<Point2D>* subjects[2] = {&repro1_a, &repro2_a};
    const std::vector<Point2D>* clips[2] = {&repro1_b, &repro2_b};
    for (std::size_t idx = 0; idx < 2; ++idx) {
        for (const double t : {0.0, 12345.678, 9.99e7}) {
            const std::vector<Point2D> a = shifted(*subjects[idx], t);
            const std::vector<Point2D> b = shifted(*clips[idx], t);
            for (int op = 0; op < 4; ++op) {
                const PolyBoolResult res = polygon_boolean(a, b, static_cast<PolygonBoolOp>(op));
                ASSERT_EQ(res.error, KernelError::None);
                ASSERT_FALSE(res.empty());
                ASSERT_TRUE(res.total_shape_area() > 0.0);
                for (const auto& loop : res.polygons) {
                    const Polygon2D poly(loop);
                    ASSERT_EQ(poly.validate(), KernelError::None);
                    ASSERT_TRUE(poly.is_simple());
                    for (const Point2D& v : loop) {
                        ASSERT_TRUE(vertex_within_eps_of_input_or_crossing(v, a, b));
                    }
                }
            }
        }
    }
    return true;
}

namespace {

bool loops_share_no_segment(const std::vector<std::vector<Point2D>>& polygons) {
    for (std::size_t i = 0; i < polygons.size(); ++i) {
        const auto& li = polygons[i];
        for (std::size_t j = i + 1; j < polygons.size(); ++j) {
            const auto& lj = polygons[j];
            for (std::size_t ei = 0; ei < li.size(); ++ei) {
                const Point2D& a1 = li[ei];
                const Point2D& a2 = li[(ei + 1) % li.size()];
                for (std::size_t ej = 0; ej < lj.size(); ++ej) {
                    const Point2D& b1 = lj[ej];
                    const Point2D& b2 = lj[(ej + 1) % lj.size()];
                    if ((a1.exact_equal(b1) && a2.exact_equal(b2)) ||
                        (a1.exact_equal(b2) && a2.exact_equal(b1))) {
                        return false;
                    }
                }
            }
        }
    }
    return true;
}

bool shapes_have_disjoint_outers(const std::vector<PolygonWithHoles>& shapes) {
    for (std::size_t i = 0; i < shapes.size(); ++i) {
        for (std::size_t j = i + 1; j < shapes.size(); ++j) {
            const PolyBoolResult inter = polygon_boolean(
                shapes[i].outer.vertices, shapes[j].outer.vertices, PolygonBoolOp::Intersection);
            if (inter.error != KernelError::None || !inter.empty()) {
                return false;
            }
        }
    }
    return true;
}

} // namespace

TEST_CASE(Boolean_CrossingRegression_R1_R2_R3) {
    // R1 (16003735): intermediate member on wrong side of input crossing.
    const std::vector<Point2D> r1_a = {
        {-1.5, -0.0015},
        {-0.0020179815172288074, -3.5179815172288075e-06},
        {-0.0020171815172288074, -5.179815172288075e-07},
        {1.5, 0.0015},
        {1.5, 0.001503},
        {-1.5, -0.001497}};
    const std::vector<Point2D> r1_b = {
        {-1.0, 0.0},
        {-0.0010950835232192895, 1.05e-06},
        {-0.0010933439320218112, -5e-07},
        {0.0017466443349386266, -8e-07},
        {1.0, -9.9e-07},
        {1.0, 0.5},
        {-1.0, 0.5}};

    // R2 (15003070): pass-through node removal must not lay an edge onto another ring's edge.
    const std::vector<Point2D> r2_a = {
        {-1.5835336188298617, 1.221646953106994},
        {1.1980408792204094e-06, 2.1244702745960938e-07},
        {5.012413739284997e-07, -1.018191201031993e-06},
        {1.3963504992385361e-06, -4.457419308759404e-07},
        {1.5835336188298617, -1.221646953106994},
        {2.1943570953833587, -0.4298801436920632},
        {-0.9727101422763647, 2.0134137625219246}};
    const std::vector<Point2D> r2_b = {
        {-2.375117181201827, 1.8327079597033156},
        {2.375117181201827, -1.8327079597033156},
        {2.3750560988541713, -1.832787136384257},
        {-2.375178263549482, 1.832628783022374}};

    // R3 (3002024): 2.5e7-long edge crossing at ~1e-7 rad requires exact crossing arithmetic.
    const std::vector<Point2D> r3_a = {
        {-26.17830954302408, -96.51267331013898},
        {-8.569305962823716, -31.592831673312542},
        {26.17830954302408, 96.51267331013898},
        {25.695746176473385, 96.6435648578541},
        {-26.660872909574778, -96.38178176242386}};
    const std::vector<Point2D> r3_b = {
        {-57.25851343799547, -214.9173227713134},
        {-26440097.54034867, -97477821.93521653},
        {-5.8766723523797095, -21.62757522465086},
        {-13089171.45364307, -48256401.977738984},
        {-5.867022231212001, -21.63018238338376},
        {-8726108.955507461, -32170916.21242562},
        {-5.86701739358956, -21.630173334217552},
        {-6544588.177762166, -24128211.934833437},
        {-5.86701429319524, -21.63016381384177},
        {47.454735205424676, 171.13340907431188}};

    const std::vector<Point2D>* subjects[3] = {&r1_a, &r2_a, &r3_a};
    const std::vector<Point2D>* clips[3] = {&r1_b, &r2_b, &r3_b};
    for (std::size_t idx = 0; idx < 3; ++idx) {
        for (const double t : {0.0, 12345.678, 9.99e7}) {
            const std::vector<Point2D> a = shifted(*subjects[idx], t);
            const std::vector<Point2D> b = shifted(*clips[idx], t);
            for (int op = 0; op < 4; ++op) {
                const PolyBoolResult res = polygon_boolean(a, b, static_cast<PolygonBoolOp>(op));
                ASSERT_EQ(res.error, KernelError::None);
                ASSERT_FALSE(res.empty());
                ASSERT_TRUE(res.total_shape_area() > 0.0);
                ASSERT_TRUE(loops_share_no_segment(res.polygons));
                ASSERT_TRUE(shapes_have_disjoint_outers(res.shapes));
                for (const auto& loop : res.polygons) {
                    const Polygon2D poly(loop);
                    ASSERT_EQ(poly.validate(), KernelError::None);
                    ASSERT_TRUE(poly.is_simple());
                    for (const Point2D& v : loop) {
                        ASSERT_TRUE(vertex_within_eps_of_input_or_crossing(v, a, b));
                    }
                }
            }
        }
    }
    return true;
}

TEST_CASE(Boolean_LongEdgeShallowAngle_VertexMoveBound) {
    // Long edges (5e5 to 5e7) crossing at shallow angles (~1e-7 rad) at
    // shifts 0, 12345.678, and 9.99e7 (within MAX_COORDINATE = 1e8).
    const std::vector<Point2D> a0 = {
        {-5.0e6, -1.0}, {5.0e6, -1.0}, {5.0e6, 0.0}, {-5.0e6, 0.0}};
    const std::vector<Point2D> b0 = {
        {-5.0e6, -0.5}, {5.0e6, 0.5}, {5.0e6, 2.5}, {-5.0e6, 1.5}};
    const std::vector<Point2D> c0 = {
        {-2.5e7, -2.5}, {2.5e7, 2.5}, {2.5e7, 4.5}, {-2.5e7, -0.5}};
    const std::vector<Point2D>* clips[2] = {&b0, &c0};
    for (std::size_t idx = 0; idx < 2; ++idx) {
        for (const double t : {0.0, 12345.678, 5.0e7}) {
            const std::vector<Point2D> a = shifted(a0, t);
            const std::vector<Point2D> b = shifted(*clips[idx], t);
            for (int op = 0; op < 4; ++op) {
                const PolyBoolResult res = polygon_boolean(a, b, static_cast<PolygonBoolOp>(op));
                ASSERT_EQ(res.error, KernelError::None);
                ASSERT_FALSE(res.empty());
                ASSERT_TRUE(loops_share_no_segment(res.polygons));
                ASSERT_TRUE(shapes_have_disjoint_outers(res.shapes));
                for (const auto& loop : res.polygons) {
                    const Polygon2D poly(loop);
                    ASSERT_EQ(poly.validate(), KernelError::None);
                    ASSERT_TRUE(poly.is_simple());
                    for (const Point2D& v : loop) {
                        ASSERT_TRUE(vertex_within_eps_of_input_or_crossing(v, a, b));
                    }
                }
            }
        }
    }
    return true;
}

TEST_CASE(Boolean_NearCollinearSnap_VertexMoveBound) {
    // R4 (16004710): near-collinear long edges whose vertices snap onto each
    // other's adjacent edges and swap sides at T = 9.99e7, creating a
    // moved-piece crossing 0.016 away while the input edges do not cross.
    // Undoing the snap on the involved vertex nodes keeps every output vertex
    // within GEOMETRIC_EPS across all 4 ops, 3 shifts, and 6 order variants.
    const std::vector<Point2D> a0 = {
        {0.80445431293587866, -1.266038419993194},
        {5.7733969359572511e-07, -2.8664576675134162e-06},
        {2.2426623939909303e-06, -1.5715830390074665e-06},
        {-9.5618704936967692e-07, 1.8777567811018056e-06},
        {-2.2032587021780692e-06, 1.5096073780868351e-06},
        {-0.80445431293587866, 1.266038419993194},
        {-0.80445178069817314, 1.2660400286485962},
        {-0.53621730204723816, 0.84407962005173853},
        {0.80445684517358418, -1.266036811337792}};
    const std::vector<Point2D> b0 = {
        {0.53621846736706824, -0.84407923517553285},
        {-0.53621829855122116, 0.84407934241922633},
        {-0.95825808495483467, 0.57597000149199873},
        {0.11417884977930182, -1.1121884688590669}};

    for (const double t : {0.0, 12345.678, 9.99e7}) {
        const std::vector<Point2D> a = shifted(a0, t);
        const std::vector<Point2D> b = shifted(b0, t);
        for (int op = 0; op < 4; ++op) {
            const PolygonBoolOp kind = static_cast<PolygonBoolOp>(op);
            for (int variant = 0; variant < 6; ++variant) {
                std::vector<Point2D> va = a;
                std::vector<Point2D> vb = b;
                if (variant == 1 || variant == 3) {
                    std::rotate(va.begin(), va.begin() + 3, va.end());
                }
                if (variant == 2 || variant == 3) {
                    std::rotate(vb.begin(), vb.begin() + 1, vb.end());
                }
                if (variant == 3) {
                    std::reverse(va.begin(), va.end());
                }
                if (variant == 4) {
                    std::reverse(vb.begin(), vb.end());
                }
                if (variant == 5) {
                    if (kind == PolygonBoolOp::Difference) {
                        continue;
                    }
                    std::swap(va, vb);
                }
                const PolyBoolResult res = polygon_boolean(va, vb, kind);
                ASSERT_EQ(res.error, KernelError::None);
                ASSERT_FALSE(res.empty());
                ASSERT_TRUE(res.total_shape_area() > 0.0);
                ASSERT_TRUE(loops_share_no_segment(res.polygons));
                ASSERT_TRUE(shapes_have_disjoint_outers(res.shapes));
                for (const auto& loop : res.polygons) {
                    const Polygon2D poly(loop);
                    ASSERT_EQ(poly.validate(), KernelError::None);
                    ASSERT_TRUE(poly.is_simple());
                    for (const Point2D& v : loop) {
                        ASSERT_TRUE(vertex_within_eps_of_input_or_crossing(v, va, vb));
                    }
                }
            }
        }
    }
    return true;
}

TEST_CASE(Boolean_ClusterMovePhantomCrossing_R4_11000082) {
    // R5 (11000082): in Difference (subject_first = true), cluster_points
    // merged B[1] into A[3] and A[1] into A[2], creating a phantom crossing of
    // A[0]->A[1] and B[0]->B[1] 0.0124 away while the input edges do not cross.
    // Prioritizing the moved endpoints in prefer_first on rebuild keeps every
    // output vertex within GEOMETRIC_EPS across all 4 ops, 3 shifts, and 6
    // order variants.
    const std::vector<Point2D> a0 = {
        {0.43240043333656769, 1.4363251330218894},
        {1.2901744858817145e-07, 2.1630667591804463e-06},
        {7.416097837389249e-07, 1.7697086133202813e-06},
        {-6.7869920013947342e-07, 1.3879895458168243e-06},
        {1.1307947005243939e-06, 6.3417801535296792e-07},
        {-1.2773674283234948e-06, -6.0063524775059197e-07},
        {-0.43240043333656769, -1.4363251330218894},
        {-0.43240330590032494, -1.4363242679337664},
        {-0.28836288036867785, -0.95752151371422334},
        {0.43239756077281044, 1.4363259981100125}};
    const std::vector<Point2D> b0 = {
        {0.28836270768295286, 0.95752125241049135},
        {6.3470765755722446e-08, 9.0432847303052444e-07},
        {1.1161909774273601e-06, 6.5114462221587861e-08},
        {9.8830307335258525e-07, -1.9200776962153167e-06},
        {-1.1574295976147598e-06, -2.1093692827778039e-06},
        {-0.28836184591382569, -0.95752151193692825},
        {0.19039791852229282, -1.1017026062519677},
        {0.76712333388819853, 0.8133398985690149}};

    for (const double t : {0.0, 12345.678, 9.99e7}) {
        const std::vector<Point2D> a = shifted(a0, t);
        const std::vector<Point2D> b = shifted(b0, t);
        for (int op = 0; op < 4; ++op) {
            const PolygonBoolOp kind = static_cast<PolygonBoolOp>(op);
            for (int variant = 0; variant < 6; ++variant) {
                std::vector<Point2D> va = a;
                std::vector<Point2D> vb = b;
                if (variant == 1 || variant == 3) {
                    std::rotate(va.begin(), va.begin() + 3, va.end());
                }
                if (variant == 2 || variant == 3) {
                    std::rotate(vb.begin(), vb.begin() + 1, vb.end());
                }
                if (variant == 3) {
                    std::reverse(va.begin(), va.end());
                }
                if (variant == 4) {
                    std::reverse(vb.begin(), vb.end());
                }
                if (variant == 5) {
                    if (kind == PolygonBoolOp::Difference) {
                        continue;
                    }
                    std::swap(va, vb);
                }
                const PolyBoolResult res = polygon_boolean(va, vb, kind);
                ASSERT_EQ(res.error, KernelError::None);
                ASSERT_FALSE(res.empty());
                ASSERT_TRUE(res.total_shape_area() > 0.0);
                ASSERT_TRUE(loops_share_no_segment(res.polygons));
                ASSERT_TRUE(shapes_have_disjoint_outers(res.shapes));
                for (const auto& loop : res.polygons) {
                    const Polygon2D poly(loop);
                    ASSERT_EQ(poly.validate(), KernelError::None);
                    ASSERT_TRUE(poly.is_simple());
                    for (const Point2D& v : loop) {
                        ASSERT_TRUE(vertex_within_eps_of_input_or_crossing(v, va, vb));
                    }
                }
            }
        }
    }
    return true;
}
