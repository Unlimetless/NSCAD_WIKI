// Direct calls to production exact-predicate and tolerance helpers.
// ACT-INTERNAL-001, 002, 003, 005, 006, 007, 008.
#include "test_framework.h"
#include "internal/exact_orient.hpp"
#include "internal/exact_crossing.hpp"
#include "internal/tolerance.hpp"
#include "internal/arc_angle.hpp"
#include "nscad/precision.hpp"

#include <bit>
#include <cmath>
#include <cstdint>
#include <limits>

using nscad::kernel::Point2D;
using nscad::kernel::policy::ANGLE_ABS;
using nscad::kernel::policy::GEOMETRIC_EPS;
using nscad::kernel::policy::MAX_COORDINATE;
namespace detail = nscad::kernel::detail;
namespace exact = nscad::kernel::detail::exact;

namespace {

std::uint64_t bits_of(double v) {
    return std::bit_cast<std::uint64_t>(v);
}

exact::ExactTerm term_from_u64(std::uint64_t mag, bool neg) {
    exact::ExactTerm t;
    t.mag = exact::big_from_u64(mag);
    t.mag.neg = neg && !t.mag.limbs.empty();
    t.pow2 = 0;
    return t;
}

} // namespace

TEST_CASE(SameValue_NanIsNotEqual) {
    volatile double nan = std::numeric_limits<double>::quiet_NaN();
    volatile double one = 1.0;
    ASSERT_FALSE(exact::same_value(nan, nan));
    ASSERT_FALSE(exact::same_value(nan, one));
    ASSERT_FALSE(exact::same_value(one, nan));

    const Point2D nan_x{nan, 0.0};
    const Point2D finite{1.0, 0.0};
    ASSERT_FALSE(exact::same_point(nan_x, finite));
    ASSERT_FALSE(exact::same_point(finite, nan_x));
    const Point2D both{nan, nan};
    ASSERT_FALSE(exact::same_point(both, both));

    const double n1 = std::bit_cast<double>(UINT64_C(0x7ff8000000000001));
    const double n2 = std::bit_cast<double>(UINT64_C(0x7ff8000000000002));
    ASSERT_TRUE(bits_of(n1) != bits_of(n2));
    ASSERT_FALSE(exact::same_value(n1, n2));
    return true;
}

TEST_CASE(SameValue_SignedZeroAndInfinity) {
    volatile double pos = 0.0;
    volatile double neg = -0.0;
    ASSERT_TRUE(exact::same_value(pos, neg));
    ASSERT_TRUE(exact::same_value(neg, pos));
    const Point2D zp{neg, neg};
    const Point2D zm{pos, pos};
    ASSERT_TRUE(exact::same_point(zp, zm));
    ASSERT_TRUE(exact::same_value(1.0, 1.0));
    ASSERT_FALSE(exact::same_value(1.0, 2.0));

    volatile double pinf = std::numeric_limits<double>::infinity();
    volatile double ninf = -std::numeric_limits<double>::infinity();
    volatile double one = 1.0;
    ASSERT_TRUE(exact::same_value(pinf, pinf));
    ASSERT_TRUE(exact::same_value(ninf, ninf));
    ASSERT_FALSE(exact::same_value(pinf, ninf));
    ASSERT_FALSE(exact::same_value(pinf, one));
    return true;
}

TEST_CASE(ExactRangeOk_Envelope) {
    const double hi = MAX_COORDINATE;
    const double tiny = std::ldexp(1.0, -400);
    ASSERT_TRUE(exact::exact_range_ok(Point2D{0.0, 0.0}));
    ASSERT_TRUE(exact::exact_range_ok(Point2D{-0.0, -0.0}));
    ASSERT_TRUE(exact::exact_range_ok(Point2D{hi, -hi}));
    ASSERT_TRUE(exact::exact_range_ok(Point2D{-hi, hi}));
    ASSERT_TRUE(exact::exact_range_ok(Point2D{tiny, 0.0}));
    ASSERT_FALSE(exact::exact_range_ok(
        Point2D{std::nextafter(hi, std::numeric_limits<double>::infinity()), 0.0}));
    ASSERT_FALSE(exact::exact_range_ok(Point2D{std::nextafter(tiny, 0.0), 0.0}));
    const double nan = std::numeric_limits<double>::quiet_NaN();
    ASSERT_FALSE(exact::exact_range_ok(Point2D{nan, 0.0}));
    ASSERT_FALSE(exact::exact_range_ok(
        Point2D{std::numeric_limits<double>::infinity(), 0.0}));
    ASSERT_FALSE(exact::exact_range_ok(
        Point2D{-std::numeric_limits<double>::infinity(), 0.0}));
    return true;
}

TEST_CASE(OrientSign_EnvelopeAndCollinear) {
    ASSERT_EQ(exact::orient_sign(Point2D{0.0, 0.0}, Point2D{1.0, 0.0}, Point2D{0.0, 1.0}), 1);
    ASSERT_EQ(exact::orient_sign(Point2D{0.0, 0.0}, Point2D{0.0, 1.0}, Point2D{1.0, 0.0}), -1);
    ASSERT_EQ(exact::orient_sign(Point2D{0.0, 0.0}, Point2D{1.0, 0.0}, Point2D{2.0, 0.0}), 0);

    const double hi = MAX_COORDINATE;
    const Point2D a{0.0, 0.0};
    const Point2D b{hi - 1.0, hi};
    const Point2D c{hi - 2.0, hi - 1.0};
    ASSERT_TRUE(exact::exact_range_ok(b));
    ASSERT_TRUE(exact::exact_range_ok(c));
    ASSERT_EQ(exact::orient_sign(a, b, c), 1);

    const double s = std::ldexp(1.0, -400);
    const Point2D bs{b.x * s, b.y * s};
    const Point2D cs{c.x * s, c.y * s};
    ASSERT_TRUE(exact::exact_range_ok(bs));
    ASSERT_TRUE(exact::exact_range_ok(cs));
    ASSERT_EQ(exact::orient_sign(Point2D{0.0, 0.0}, bs, cs), 1);
    return true;
}

TEST_CASE(SegmentsMeet_ProperAndSeparated) {
    ASSERT_TRUE(exact::on_closed_segment(Point2D{0.0, 0.0}, Point2D{4.0, 6.0}, Point2D{2.0, 3.0}));
    ASSERT_FALSE(exact::on_closed_segment(Point2D{0.0, 0.0}, Point2D{4.0, 6.0}, Point2D{6.0, 9.0}));
    ASSERT_TRUE(exact::segments_meet(Point2D{0.0, 0.0}, Point2D{4.0, 2.0},
                                     Point2D{0.0, 1.0}, Point2D{4.0, 1.0}));
    ASSERT_FALSE(exact::segments_meet(Point2D{0.0, 0.0}, Point2D{1.0, 0.0},
                                      Point2D{0.0, 2.0}, Point2D{1.0, 2.0}));
    return true;
}

TEST_CASE(ExactCrossing_RoundedHits) {
    Point2D hit{0.0, 0.0};
    ASSERT_TRUE(exact::exact_proper_crossing(Point2D{5.0, 0.0}, Point2D{5.0, 10.0},
                                             Point2D{0.0, 7.0}, Point2D{10.0, 7.0}, hit));
    ASSERT_EQ(bits_of(hit.x), bits_of(5.0));
    ASSERT_EQ(bits_of(hit.y), bits_of(7.0));

    const double hi = MAX_COORDINATE;
    ASSERT_TRUE(exact::exact_proper_crossing(Point2D{0.0, 0.0}, Point2D{hi, 0.0},
                                             Point2D{0.0, 1.0}, Point2D{hi, -1.0}, hit));
    ASSERT_EQ(bits_of(hit.x), bits_of(hi / 2.0));
    ASSERT_EQ(bits_of(hit.y), bits_of(0.0));

    Point2D sent{42.0, -7.0};
    ASSERT_FALSE(exact::exact_proper_crossing(Point2D{0.0, 0.0}, Point2D{1.0, 0.0},
                                              Point2D{3.0, 0.0}, Point2D{4.0, 0.0}, sent));
    ASSERT_EQ(bits_of(sent.x), bits_of(42.0));
    ASSERT_EQ(bits_of(sent.y), bits_of(-7.0));
    ASSERT_FALSE(exact::exact_proper_crossing(Point2D{0.0, 0.0}, Point2D{1.0, 0.0},
                                              Point2D{0.0, 1.0}, Point2D{1.0, 1.0}, sent));
    ASSERT_EQ(bits_of(sent.x), bits_of(42.0));
    ASSERT_EQ(bits_of(sent.y), bits_of(-7.0));
    return true;
}

TEST_CASE(DivTerm_TiesAndEmptyNumerator) {
    const std::uint64_t p52 = std::uint64_t{1} << 52;
    const std::uint64_t p53 = std::uint64_t{1} << 53;
    const std::uint64_t p54 = std::uint64_t{1} << 54;
    const double tie_even = exact::div_term_to_double(term_from_u64(p53 + 1u, false),
                                                      term_from_u64(p53, false));
    ASSERT_EQ(bits_of(tie_even), bits_of(1.0));
    const double tie_up = exact::div_term_to_double(term_from_u64(p53 + 3u, false),
                                                    term_from_u64(p53, false));
    ASSERT_EQ(bits_of(tie_up), bits_of(std::ldexp(1.0, -51) + 1.0));
    const double tie_two = exact::div_term_to_double(term_from_u64(p53 + 1u, false),
                                                     term_from_u64(p52, false));
    ASSERT_EQ(bits_of(tie_two), bits_of(2.0));
    const double tie_next = exact::div_term_to_double(term_from_u64(p54 + 3u, false),
                                                      term_from_u64(p54, false));
    ASSERT_EQ(bits_of(tie_next), bits_of(std::nextafter(1.0, 2.0)));

    exact::ExactTerm zero;
    const double pos0 = exact::div_term_to_double(zero, term_from_u64(1u, true));
    ASSERT_EQ(bits_of(pos0), std::uint64_t{0});
    return true;
}

TEST_CASE(DivTerm_EmptyDenominatorIsNan) {
    exact::ExactTerm empty;
    const double bad = exact::div_term_to_double(term_from_u64(1u, false), empty);
    ASSERT_TRUE(std::isnan(bad));
    // Old misuse value was 4.0 (verify.md bits 4616189618054758400).
    ASSERT_TRUE(bits_of(bad) != UINT64_C(4616189618054758400));
    return true;
}

TEST_CASE(ArcAngleTol_ValidZeroAndInvalid) {
    ASSERT_EQ(bits_of(detail::arc_angle_tol(MAX_COORDINATE)), bits_of(ANGLE_ABS));
    ASSERT_EQ(bits_of(detail::arc_angle_tol(1.0)), bits_of(GEOMETRIC_EPS));
    ASSERT_EQ(bits_of(detail::arc_angle_tol(50.0)), bits_of(GEOMETRIC_EPS / 50.0));
    const double over = std::nextafter(MAX_COORDINATE, std::numeric_limits<double>::infinity());
    ASSERT_EQ(bits_of(detail::arc_angle_tol(over)), bits_of(ANGLE_ABS));

    volatile double pos0 = 0.0;
    volatile double neg0 = -0.0;
    ASSERT_TRUE(std::isinf(detail::arc_angle_tol(pos0)) && detail::arc_angle_tol(pos0) > 0.0);
    ASSERT_TRUE(std::isinf(detail::arc_angle_tol(neg0)) && detail::arc_angle_tol(neg0) > 0.0);

    const double den = std::numeric_limits<double>::denorm_min();
    ASSERT_TRUE(std::fpclassify(den) == FP_SUBNORMAL);
    ASSERT_TRUE(std::isinf(detail::arc_angle_tol(den)) && detail::arc_angle_tol(den) > 0.0);

    volatile double neg = -1.0;
    volatile double nan = std::numeric_limits<double>::quiet_NaN();
    volatile double pinf = std::numeric_limits<double>::infinity();
    volatile double ninf = -std::numeric_limits<double>::infinity();
    ASSERT_TRUE(std::isnan(detail::arc_angle_tol(neg)));
    ASSERT_TRUE(std::isnan(detail::arc_angle_tol(nan)));
    ASSERT_TRUE(std::isnan(detail::arc_angle_tol(pinf)));
    ASSERT_TRUE(std::isnan(detail::arc_angle_tol(ninf)));
    ASSERT_TRUE(bits_of(detail::arc_angle_tol(neg)) != bits_of(ANGLE_ABS));
    return true;
}

TEST_CASE(ParamBounds_StrictAndInclusive) {
    const double len = 2.0 * MAX_COORDINATE;
    const double t_edge = GEOMETRIC_EPS / len;
    ASSERT_TRUE(detail::param_inside(0.5, len));
    ASSERT_FALSE(detail::param_inside(t_edge, len));
    ASSERT_FALSE(detail::param_inside(0.5, 0.0));
    ASSERT_FALSE(detail::param_inside(0.5, -1.0));
    ASSERT_FALSE(detail::param_before_start(-t_edge, len));
    // t = 1 + GEOMETRIC_EPS/len rounds, so the end product is above the
    // constant and param_after_end is true (verify.md:149). Do not invert it.
    ASSERT_TRUE(detail::param_after_end(1.0 + t_edge, len));
    ASSERT_TRUE(detail::param_on_segment(-t_edge, len));
    const double t_out = std::nextafter(-t_edge, -std::numeric_limits<double>::infinity());
    ASSERT_FALSE(detail::param_on_segment(t_out, len));
    const double hyp = std::hypot(len, len);
    const double t_hyp = -(GEOMETRIC_EPS / hyp);
    ASSERT_TRUE(detail::param_on_segment(t_hyp, hyp));
    const double t_hyp_out = std::nextafter(t_hyp, -std::numeric_limits<double>::infinity());
    ASSERT_TRUE(detail::param_on_segment(t_hyp_out, hyp));
    ASSERT_TRUE(detail::param_on_segment(0.5, 0.0));
    ASSERT_FALSE(detail::param_on_segment(0.5, -1.0));
    ASSERT_TRUE(detail::same_param(0.0, t_edge, len));
    ASSERT_TRUE(detail::same_param(0.0, 100.0, 0.0));
    volatile double nan = std::numeric_limits<double>::quiet_NaN();
    ASSERT_FALSE(detail::param_inside(nan, len));
    ASSERT_FALSE(detail::param_on_segment(nan, len));
    ASSERT_FALSE(detail::same_param(nan, 0.0, len));
    return true;
}

TEST_CASE(LengthReaches_MaxCoordinate) {
    const double need = MAX_COORDINATE;
    const double thr = need - GEOMETRIC_EPS;
    ASSERT_TRUE(detail::length_reaches(thr, need));
    ASSERT_FALSE(detail::length_reaches(std::nextafter(thr, 0.0), need));
    volatile double nan = std::numeric_limits<double>::quiet_NaN();
    ASSERT_FALSE(detail::length_reaches(nan, need));
    ASSERT_TRUE(detail::length_reaches(std::numeric_limits<double>::infinity(), need));
    return true;
}

TEST_CASE(ClearanceSlack_DrawingAndMaxCoordinate) {
    using nscad::kernel::policy::CLEARANCE_SLACK;
    ASSERT_EQ(bits_of(detail::clearance_slack(0.0)), bits_of(CLEARANCE_SLACK));
    ASSERT_EQ(bits_of(detail::clearance_slack(1.0)), bits_of(CLEARANCE_SLACK));
    ASSERT_EQ(bits_of(detail::clearance_slack(-1.0)), bits_of(CLEARANCE_SLACK));

    const double expected_max =
        64.0 * std::numeric_limits<double>::epsilon() * MAX_COORDINATE;
    ASSERT_EQ(bits_of(detail::clearance_slack(MAX_COORDINATE)), bits_of(expected_max));
    ASSERT_EQ(bits_of(detail::clearance_slack(-MAX_COORDINATE)), bits_of(expected_max));
    ASSERT_NEAR(detail::clearance_slack(MAX_COORDINATE), 1.4210854715202004e-06, 1e-21);
    return true;
}

TEST_CASE(IsDegenerateLengthSq_ClosedBoundaryAndNaN) {
    using nscad::kernel::policy::MIN_LEN_SQ;
    ASSERT_TRUE(detail::is_degenerate_length_sq(0.0));
    ASSERT_TRUE(detail::is_degenerate_length_sq(-0.0));
    ASSERT_TRUE(detail::is_degenerate_length_sq(-1.0));
    ASSERT_TRUE(detail::is_degenerate_length_sq(MIN_LEN_SQ));
    ASSERT_FALSE(detail::is_degenerate_length_sq(std::nextafter(MIN_LEN_SQ, 1.0)));

    volatile double nan = std::numeric_limits<double>::quiet_NaN();
    ASSERT_TRUE(detail::is_degenerate_length_sq(nan));
    return true;
}

TEST_CASE(SegmentParallelTol_RegimesSymmetryAndInvalid) {
    using nscad::kernel::policy::PARALLEL_REL_TOL;
    ASSERT_EQ(bits_of(detail::segment_parallel_tol(1.0, 1.0)), bits_of(PARALLEL_REL_TOL));
    ASSERT_EQ(bits_of(detail::segment_parallel_tol(10.0, 1.0)), bits_of(PARALLEL_REL_TOL));
    ASSERT_EQ(bits_of(detail::segment_parallel_tol(100.0, 1.0)), bits_of(GEOMETRIC_EPS / 100.0));
    ASSERT_EQ(bits_of(detail::segment_parallel_tol(1e6, 1.0)), bits_of(GEOMETRIC_EPS / 1e6));
    ASSERT_EQ(bits_of(detail::segment_parallel_tol(1.0, 1e6)), bits_of(GEOMETRIC_EPS / 1e6));
    ASSERT_EQ(bits_of(detail::segment_parallel_tol(2e8, 1.0)), bits_of(ANGLE_ABS));
    ASSERT_EQ(bits_of(detail::segment_parallel_tol(1.0, 2e8)), bits_of(ANGLE_ABS));

    volatile double zero = 0.0;
    volatile double neg  = -1.0;
    volatile double nan  = std::numeric_limits<double>::quiet_NaN();
    volatile double pinf = std::numeric_limits<double>::infinity();
    volatile double ninf = -std::numeric_limits<double>::infinity();
    ASSERT_TRUE(std::isnan(detail::segment_parallel_tol(zero, 1.0)));
    ASSERT_TRUE(std::isnan(detail::segment_parallel_tol(1.0, zero)));
    ASSERT_TRUE(std::isnan(detail::segment_parallel_tol(neg, 1.0)));
    ASSERT_TRUE(std::isnan(detail::segment_parallel_tol(nan, 1.0)));
    ASSERT_TRUE(std::isnan(detail::segment_parallel_tol(1.0, nan)));
    ASSERT_TRUE(std::isnan(detail::segment_parallel_tol(pinf, 1.0)));
    ASSERT_TRUE(std::isnan(detail::segment_parallel_tol(1.0, ninf)));
    return true;
}

TEST_CASE(AngleOnArc_RadiusScaledWrapZeroAndInvalid) {
    using nscad::kernel::PI;
    // Small radius (r = 0.01 m -> tol = 1e-4 rad): 0.5 um outside either end passes, 2 um fails.
    ASSERT_TRUE(detail::angle_on_arc(0.5 * PI + 5e-5, 0.0, 0.5 * PI, 0.01));
    ASSERT_TRUE(detail::angle_on_arc(-5e-5, 0.0, 0.5 * PI, 0.01));
    ASSERT_FALSE(detail::angle_on_arc(0.5 * PI + 2e-4, 0.0, 0.5 * PI, 0.01));

    // Large radius (r = 1e6 m -> tol = 1e-12 rad): 5e-10 rad (0.5 mm) past end fails.
    ASSERT_FALSE(detail::angle_on_arc(0.5 * PI + 5e-10, 0.0, 0.5 * PI, 1e6));
    ASSERT_TRUE(detail::angle_on_arc(0.5 * PI + 5e-13, 0.0, 0.5 * PI, 1e6));

    // Full turn (start == end) accepts any finite angle.
    ASSERT_TRUE(detail::angle_on_arc(1.23, 0.5, 0.5, 10.0));

    // Zero radius (+0.0 and -0.0) accepts any finite angle.
    volatile double pos0 = 0.0;
    volatile double neg0 = -0.0;
    ASSERT_TRUE(detail::angle_on_arc(2.5, 0.0, 0.5 * PI, pos0));
    ASSERT_TRUE(detail::angle_on_arc(2.5, 0.0, 0.5 * PI, neg0));

    // Invalid radius (negative, NaN, +/-Inf) and non-finite angles fail closed.
    volatile double neg  = -1.0;
    volatile double nan  = std::numeric_limits<double>::quiet_NaN();
    volatile double pinf = std::numeric_limits<double>::infinity();
    volatile double ninf = -std::numeric_limits<double>::infinity();
    ASSERT_FALSE(detail::angle_on_arc(0.25, 0.0, 0.5 * PI, neg));
    ASSERT_FALSE(detail::angle_on_arc(0.25, 0.0, 0.5 * PI, nan));
    ASSERT_FALSE(detail::angle_on_arc(0.25, 0.0, 0.5 * PI, pinf));
    ASSERT_FALSE(detail::angle_on_arc(0.25, 0.0, 0.5 * PI, ninf));
    ASSERT_FALSE(detail::angle_on_arc(nan, 0.0, 0.5 * PI, 1.0));
    ASSERT_FALSE(detail::angle_on_arc(pinf, 0.0, 0.5 * PI, 1.0));
    ASSERT_FALSE(detail::angle_on_arc(0.25, nan, 0.5 * PI, 1.0));
    ASSERT_FALSE(detail::angle_on_arc(0.25, 0.0, nan, 1.0));
    ASSERT_FALSE(detail::angle_on_arc(nan, 0.0, 0.5 * PI, pos0));
    return true;
}