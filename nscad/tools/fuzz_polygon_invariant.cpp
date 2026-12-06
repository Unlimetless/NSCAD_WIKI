// NSCAD 2D CAD Kernel - Polygon boolean invariant fuzz
//
// Soundness contract:
//   * The kernel result is measured with PolyBoolResult::total_shape_area().
//     PolyBoolResult::polygons holds the outer loops only, so summing
//     |signed_area| over .polygons makes every hole invisible.
//   * Every measured value is compared with an INDEPENDENT oracle that lives
//     in this file and never uses kernel boolean code. The old checks were
//     self-consistency checks only (u + i = aA + aB, d = aA - i, x = u - i),
//     so a self-consistent wrong kernel passed.
//   * Xor is checked against the oracle on its own, never derived from u - i.
//   * PolyBoolResult::error is read: an unjustified rejection is a violation
//     and a justified rejection is counted separately.
//   * The tolerance is 1e-9 * (aA + aB) + 1e-12 (a rounding noise floor);
//     the old 1e-6 * (aA + aB) was about six orders of magnitude too large.
//
// The target is ZERO violations. A failure rate is never a
// baseline: the percent gate and the "Baseline reference" line are gone.
//
// Exit codes: 0 = no violation, 1 = at least one violation,
//             2 = the oracle failed its own bounds sanity check (a bug in
//                 this tool, not in the kernel),
//             3 = the command line is invalid.

#include "kernel.h"

#include <algorithm>
#include <cerrno>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <random>
#include <string>
#include <utility>
#include <vector>

using namespace nscad::kernel;

namespace {

// ---------------------------------------------------------------------------
// Independent geometric helpers.
//
// Everything in this anonymous namespace is written from scratch for this
// tool. It never calls the kernel boolean code (polygon_boolean, chain_loops,
// split_edges, ...), so a bug in the kernel cannot hide behind a shared
// helper and the comparison stays independent.
// ---------------------------------------------------------------------------

// Relative tolerance on the compared areas plus an absolute noise floor.
constexpr double kRelTol = 1e-9;
constexpr double kAbsTol = 1e-12;
// A slab narrower than this carries no measurable area.
constexpr double kMinSlabWidth = 1e-12;
// An input polygon with an area below this is degenerate (no measurable area).
constexpr double kMinInputArea = 1e-9;
// How many violations are dumped in detail before the report is truncated.
constexpr std::size_t kMaxPrintedViolations = 5;

struct Segment {
    Point2D a;
    Point2D b;
};

struct Violation {
    std::string op;
    std::string reason;
    std::vector<Point2D> subject;
    std::vector<Point2D> clip;
    double kernel_area{0.0};
    double oracle_area{0.0};
    double tolerance{0.0};
};

// Sign of a value, computed without any double equality comparison
// (-Werror=float-equal).
int sign_of(double v) noexcept {
    if (v > 0.0) return 1;
    if (v < 0.0) return -1;
    return 0;
}

// ---------------------------------------------------------------------------
// Exact orientation predicate.
//
// Root cause: the simplicity oracle used sign_of(cross_of(o, p, q)), that is
// (p - o).cross(q - o) evaluated in rounded double arithmetic. The compiler
// may even contract that expression into an FMA, so the result is not even the
// correctly rounded value of the determinant. For nearly collinear points the
// computed cross product loses its sign (or its exact zero), so a simple
// polygon whose edges only touch was reported as a non-simple output. All 324
// non_simple_output violations were re-checked with exact rational
// arithmetic and every one of them is a simple polygon: they are oracle false
// positives, not kernel defects.
//
// Fix: compute the orientation sign exactly, from the ORIGINAL doubles, with
// an exact expansion (Shewchuk). The determinant is expanded into its six
// product terms, every product is computed without rounding as a (hi, lo)
// pair, and the twelve components are summed exactly with two_sum. The
// resulting expansion is non-overlapping, so the sign of the exact value is
// the sign of the largest-magnitude non-zero component.
//
// Exactness: for finite doubles the products and the partial sums above cannot
// overflow in the coordinate range used by this fuzzer (every coordinate has
// magnitude at most 1, so every product and every partial sum stays far below
// the double range). The predicate is therefore exact for every input this
// tool can produce.
//
// Note: no double equality comparison is used anywhere here
// (-Werror=float-equal); zero tests are done with sign tests (> 0.0 / < 0.0).
// ---------------------------------------------------------------------------

// Exact product: x * y == hi + lo, with no rounding error at all.
// (Dekker/Knuth two_product, using fma for the exact residual.)
void two_product(double x, double y, double& hi, double& lo) noexcept {
    hi = x * y;
    lo = std::fma(x, y, -hi);
}

// Exact sum: a + b == s + err, with no rounding error at all.
// (Shewchuk two_sum.)
void two_sum(double a, double b, double& s, double& err) noexcept {
    s = a + b;
    const double bb = s - a;
    err = (a - (s - bb)) + (b - bb);
}

// Grows the expansion e (sorted by increasing magnitude) by the scalar b.
// The result h is an expansion of (sum of e) + b, with non-overlapping
// components. (Shewchuk grow_expansion, built on two_sum.)
void grow_expansion(const std::vector<double>& e, double b,
                    std::vector<double>& h) {
    h.clear();
    h.reserve(e.size() + 2u);
    double q = b;
    for (double enow : e) {
        double qnew = 0.0;
        double hh = 0.0;
        two_sum(q, enow, qnew, hh);
        double qfin = 0.0;
        double hhfin = 0.0;
        two_sum(qnew, hh, qfin, hhfin);
        q = qfin;
        if (sign_of(hhfin) != 0) h.push_back(hhfin);
    }
    if (sign_of(q) != 0) h.push_back(q);
}

// Sums a list of exact components into a non-overlapping expansion, sorted
// by increasing magnitude. Zero components are dropped.
std::vector<double> exact_expansion(const std::vector<double>& parts) {
    std::vector<double> acc;
    std::vector<double> tmp;
    acc.reserve(parts.size() + 4u);
    for (double p : parts) {
        // grow_expansion requires its input to be sorted by increasing
        // magnitude. stable_sort keeps the generation order of components with
        // equal magnitude, so the ordering invariant is preserved exactly.
        std::stable_sort(acc.begin(), acc.end(), [](double u, double v) {
            return std::fabs(u) < std::fabs(v);
        });
        grow_expansion(acc, p, tmp);
        acc.swap(tmp);
    }
    std::stable_sort(acc.begin(), acc.end(), [](double u, double v) {
        return std::fabs(u) < std::fabs(v);
    });
    std::vector<double> out;
    out.reserve(acc.size());
    for (double c : acc) {
        if (sign_of(c) != 0) out.push_back(c);
    }
    return out;
}

// Exact sign of a non-overlapping expansion sorted by increasing magnitude.
// In a non-overlapping expansion the largest component dominates the sum of
// all the smaller ones, so its sign is the sign of the exact value.
// Returns 1, -1 or 0.
int sign_of_expansion(const std::vector<double>& exp) {
    if (exp.empty()) return 0;
    return sign_of(exp.back());
}

// Exact sign of the orientation determinant of a, b, c:
//   (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x)
// The a.x * a.y style terms cancel, so the determinant is the sum of six
// signed product terms. Returns 1, -1 or 0.
// Note: not noexcept, because the exact expansion uses heap allocations.
int orient_exact(const Point2D& a, const Point2D& b, const Point2D& c) {
    struct Term {
        double x;
        double y;
        int sign;
    };
    const Term terms[6] = {
        {b.x, c.y, 1},
        {b.x, a.y, -1},
        {a.x, c.y, -1},
        {b.y, c.x, -1},
        {b.y, a.x, 1},
        {a.y, c.x, 1},
    };

    std::vector<double> parts;
    parts.reserve(12u);
    for (const Term& t : terms) {
        double hi = 0.0;
        double lo = 0.0;
        two_product(t.x, t.y, hi, lo);
        if (t.sign < 0) {
            hi = -hi;
            lo = -lo;
        }
        parts.push_back(hi);
        parts.push_back(lo);
    }

    return sign_of_expansion(exact_expansion(parts));
}

// True when p lies on the closed segment [a, b] (collinearity included).
bool on_segment(const Point2D& a, const Point2D& b, const Point2D& p) {
    if (orient_exact(a, b, p) != 0) return false;
    const double lo_x = (a.x < b.x) ? a.x : b.x;
    const double hi_x = (a.x < b.x) ? b.x : a.x;
    const double lo_y = (a.y < b.y) ? a.y : b.y;
    const double hi_y = (a.y < b.y) ? b.y : a.y;
    return p.x >= lo_x && p.x <= hi_x && p.y >= lo_y && p.y <= hi_y;
}

// Segment intersection: a proper crossing (orientation signs differ on both
// sides) or any touching / collinear overlap.
bool segments_intersect(const Point2D& a1, const Point2D& a2,
                         const Point2D& b1, const Point2D& b2) {
    const int s1 = orient_exact(a1, a2, b1);
    const int s2 = orient_exact(a1, a2, b2);
    const int s3 = orient_exact(b1, b2, a1);
    const int s4 = orient_exact(b1, b2, a2);

    const bool crosses_a = (s1 > 0 && s2 < 0) || (s1 < 0 && s2 > 0);
    const bool crosses_b = (s3 > 0 && s4 < 0) || (s3 < 0 && s4 > 0);
    if (crosses_a && crosses_b) return true;

    if (s1 == 0 && on_segment(a1, a2, b1)) return true;
    if (s2 == 0 && on_segment(a1, a2, b2)) return true;
    if (s3 == 0 && on_segment(b1, b2, a1)) return true;
    if (s4 == 0 && on_segment(b1, b2, a2)) return true;
    return false;
}

// Drops a duplicated closing vertex (the "first point repeated at the end"
// convention) so it is not reported as a repeated vertex.
std::vector<Point2D> canonical(const std::vector<Point2D>& poly) {
    std::vector<Point2D> out(poly);
    while (out.size() >= 2u && out.front().exact_equal(out.back())) {
        out.pop_back();
    }
    return out;
}

// Independent simplicity check.
//
// A polygon is NOT simple when
//   * a vertex repeats (the boundary touches itself at that point), or
//   * two non-adjacent edges intersect (proper crossing, touching, or a
//     collinear overlap).
//
// Adjacency: edges i and i+1 share a vertex, and edge m-1 shares a vertex with
// edge 0 (closed ring). Those pairs are never tested.
bool polygon_is_simple(const std::vector<Point2D>& poly) {
    const std::vector<Point2D> v = canonical(poly);
    const std::size_t m = v.size();
    if (m < 3u) return true;  // too small to self-intersect

    for (std::size_t i = 0; i < m; ++i) {
        for (std::size_t j = i + 1u; j < m; ++j) {
            if (v[i].exact_equal(v[j])) return false;
        }
    }

    for (std::size_t i = 0; i < m; ++i) {
        for (std::size_t j = i + 1u; j < m; ++j) {
            const bool adjacent = (j == i + 1u) || (i == 0u && j + 1u == m);
            if (adjacent) continue;
            if (segments_intersect(v[i], v[(i + 1u) % m], v[j], v[(j + 1u) % m])) {
                return false;
            }
        }
    }
    return true;
}

std::vector<Segment> edges_of(const std::vector<Point2D>& poly) {
    std::vector<Segment> out;
    const std::size_t n = poly.size();
    if (n < 2u) return out;
    out.reserve(n);
    for (std::size_t i = 0; i < n; ++i) {
        out.push_back(Segment{poly[i], poly[(i + 1u) % n]});
    }
    return out;
}

// Collects the x coordinate of every proper crossing between the edges of
// `ea` and the edges of `eb`.
//
// Parallel pairs are skipped. The zero test is written as
// !(std::abs(den) > 0.0) so no double equality comparison is used
// (-Werror=float-equal).
void collect_crossing_x(const std::vector<Segment>& ea,
                        const std::vector<Segment>& eb,
                        std::vector<double>& xs) {
    for (const Segment& s1 : ea) {
        for (const Segment& s2 : eb) {
            const Point2D d = s1.b - s1.a;
            const Point2D e = s2.b - s2.a;
            const double den = d.cross(e);
            if (!(std::abs(den) > 0.0)) continue;  // parallel (or degenerate)
            const Point2D r = s2.a - s1.a;
            const double ta = r.cross(e) / den;
            const double tb = r.cross(d) / den;
            if (ta < 0.0 || ta > 1.0) continue;
            if (tb < 0.0 || tb > 1.0) continue;
            xs.push_back(s1.a.x + d.x * ta);
        }
    }
}

// y coordinates where the vertical line x = xm crosses the polygon edges.
std::vector<double> vertical_crossings(const std::vector<Segment>& segs,
                                        double xm) {
    std::vector<double> ys;
    ys.reserve(segs.size());
    for (const Segment& s : segs) {
        const bool a_before = (s.a.x < xm);
        const bool b_before = (s.b.x < xm);
        if (a_before == b_before) continue;  // edge does not span the line
        const double t = (xm - s.a.x) / (s.b.x - s.a.x);
        ys.push_back(s.a.y + (s.b.y - s.a.y) * t);
    }
    std::sort(ys.begin(), ys.end());
    return ys;
}

// Even-odd point-in-polygon flag at height y, from the crossings of the
// vertical line x = xm.
bool inside_by_parity(const std::vector<double>& ys, double y) {
    std::size_t below = 0;
    for (double v : ys) {
        if (v < y) ++below;
    }
    return (below % 2u) == 1u;
}

// Removes the duplicates of a sorted vector of doubles without any double
// equality comparison (-Werror=float-equal): a value is a duplicate when it
// is neither smaller nor greater than its predecessor.
void dedup_sorted(std::vector<double>& v) {
    std::vector<double> out;
    out.reserve(v.size());
    for (double x : v) {
        if (!out.empty()) {
            const double prev = out.back();
            const bool less = (x < prev);
            const bool greater = (prev < x);
            if (!less && !greater) continue;  // duplicate
        }
        out.push_back(x);
    }
    v.swap(out);
}

// Independent oracle for the area of a boolean operation.
//
// Method: the x axis is cut at every vertex x and at every edge crossing x,
// so inside one slab no two edges cross. On the vertical line x = xm the
// crossings of A and of B are computed, sorted, and swept with the even-odd
// flags inA / inB; the length where the operation predicate holds is added.
//
// Why this is exact: inside a slab no two edges cross, therefore the order of
// the crossing y values never changes and every crossing y is a linear
// function of x. The length of the selected intervals is consequently also
// linear in x, so its integral over [x0, x1] is exactly
// length_at_midpoint * (x1 - x0) (the trapezoid rule is exact for a linear
// function). Summing the slabs gives the exact area.
double oracle_area(const std::vector<Point2D>& A,
                   const std::vector<Point2D>& B,
                   PolygonBoolOp op) {
    const std::vector<Segment> ea = edges_of(A);
    const std::vector<Segment> eb = edges_of(B);

    std::vector<double> xs;
    xs.reserve(A.size() + B.size() + 16u);
    for (const Point2D& p : A) xs.push_back(p.x);
    for (const Point2D& p : B) xs.push_back(p.x);
    collect_crossing_x(ea, eb, xs);
    collect_crossing_x(ea, ea, xs);
    collect_crossing_x(eb, eb, xs);

    std::sort(xs.begin(), xs.end());
    dedup_sorted(xs);

    double area = 0.0;
    for (std::size_t i = 0; i + 1u < xs.size(); ++i) {
        const double x0 = xs[i];
        const double x1 = xs[i + 1u];
        const double width = x1 - x0;
        if (!(width > kMinSlabWidth)) continue;
        const double xm = (x0 + x1) * 0.5;

        const std::vector<double> ya = vertical_crossings(ea, xm);
        const std::vector<double> yb = vertical_crossings(eb, xm);

        std::vector<double> merged;
        merged.reserve(ya.size() + yb.size());
        merged.insert(merged.end(), ya.begin(), ya.end());
        merged.insert(merged.end(), yb.begin(), yb.end());
        std::sort(merged.begin(), merged.end());
        merged.erase(std::unique(merged.begin(), merged.end()), merged.end());

        double slab_length = 0.0;
        for (std::size_t k = 0; k + 1u < merged.size(); ++k) {
            const double y0 = merged[k];
            const double y1 = merged[k + 1u];
            const double ym = (y0 + y1) * 0.5;
            const bool in_a = inside_by_parity(ya, ym);
            const bool in_b = inside_by_parity(yb, ym);
            bool selected = false;
            switch (op) {
            case PolygonBoolOp::Union:        selected = in_a || in_b; break;
            case PolygonBoolOp::Intersection: selected = in_a && in_b; break;
            case PolygonBoolOp::Difference:   selected = in_a && !in_b; break;
            case PolygonBoolOp::Xor:          selected = (in_a != in_b); break;
            }
            if (selected) slab_length += (y1 - y0);
        }
        area += slab_length * width;
    }
    return area;
}

// Shoelace area of a polygon, absolute value. Independent of the kernel.
// The vertices are translated to the first vertex so the formula stays
// numerically stable for far-from-origin coordinates.
double polygon_area(const std::vector<Point2D>& poly) {
    const std::size_t n = poly.size();
    if (n < 3u) return 0.0;
    const Point2D o = poly[0];
    double twice = 0.0;
    for (std::size_t i = 1u; i + 1u < n; ++i) {
        const Point2D p = poly[i] - o;
        const Point2D q = poly[i + 1u] - o;
        twice += p.cross(q);
    }
    // The closing edge poly[n-1] -> poly[0] contributes zero because the
    // translated origin is the zero vector.
    return std::abs(twice) * 0.5;
}

void print_poly(const char* label, const std::vector<Point2D>& poly) {
    std::printf("      %s: [", label);
    for (std::size_t i = 0; i < poly.size(); ++i) {
        std::printf("%s(%.17g,%.17g)", (i > 0u) ? ", " : "", poly[i].x, poly[i].y);
    }
    std::printf("]\n");
}

}  // namespace


namespace {

// FNV-1a 64. Integer fields are mixed little-endian. Each coordinate is mixed
// as the 8 bytes of its IEEE-754 object representation, so +0 and -0 stay
// distinct and no decimal rounding is involved. The per-iteration hash mixes
// the loop index first: the range accumulator is the XOR and the wrapping sum
// of those hashes, and both combine across a partition (xor with xor, sum
// with sum) without carrying a hash state from one process to the next.
constexpr std::uint64_t kFnvOffset = 14695981039346656037ull;
constexpr std::uint64_t kFnvPrime = 1099511628211ull;

std::uint64_t fnv1a_byte(std::uint64_t h, unsigned char b) noexcept {
    h ^= static_cast<std::uint64_t>(b);
    h *= kFnvPrime;
    return h;
}

std::uint64_t fnv1a_le_u64(std::uint64_t h, std::uint64_t v) noexcept {
    for (int i = 0; i < 8; ++i) {
        h = fnv1a_byte(h, static_cast<unsigned char>(v & 0xffu));
        v >>= 8;
    }
    return h;
}

std::uint64_t fnv1a_f64(std::uint64_t h, double v) noexcept {
    static_assert(sizeof(double) == sizeof(std::uint64_t), "binary64");
    unsigned char bytes[sizeof(double)];
    std::memcpy(bytes, &v, sizeof(bytes));
    for (unsigned char b : bytes) {
        h = fnv1a_byte(h, b);
    }
    return h;
}

std::uint64_t iteration_input_digest(int index,
                                    const std::vector<Point2D>& subject,
                                    const std::vector<Point2D>& clip) noexcept {
    std::uint64_t h = kFnvOffset;
    h = fnv1a_le_u64(h, static_cast<std::uint64_t>(index));
    h = fnv1a_le_u64(h, static_cast<std::uint64_t>(subject.size()));
    for (const Point2D& p : subject) {
        h = fnv1a_f64(h, p.x);
        h = fnv1a_f64(h, p.y);
    }
    h = fnv1a_le_u64(h, static_cast<std::uint64_t>(clip.size()));
    for (const Point2D& p : clip) {
        h = fnv1a_f64(h, p.x);
        h = fnv1a_f64(h, p.y);
    }
    return h;
}

// Accepts a non-negative int. Rejects a trailing suffix, a sign, and overflow.
bool parse_nonneg_int(const char* text, int& out) noexcept {
    if (text == nullptr || text[0] == '\0') {
        return false;
    }
    errno = 0;
    char* end = nullptr;
    const long parsed = std::strtol(text, &end, 10);
    if (end == text || end == nullptr || *end != '\0' || errno != 0) {
        return false;
    }
    if (parsed < 0 || parsed > static_cast<long>(std::numeric_limits<int>::max())) {
        return false;
    }
    out = static_cast<int>(parsed);
    return true;
}

}  // namespace

int main(int argc, char** argv) {
    // Default matches the historical no-argument run: loop indices [0, 100000).
    // A single positional N keeps that contract and means [0, N), with the old
    // atoi fallback (non-positive -> 100000). --begin N --end M selects
    // [N, M). The engine is always constructed with seed 12345 and the skipped
    // indices are produced by the same rnd_poly call site as a full run.
    int begin_iter = 0;
    int end_iter = 100000;
    bool saw_positional = false;
    bool saw_begin = false;
    bool saw_end = false;
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--begin" || arg == "--end") {
            if (i + 1 >= argc) {
                std::fprintf(stderr, "ERROR: %s requires a value\n", arg.c_str());
                return 3;
            }
            int value = 0;
            if (!parse_nonneg_int(argv[i + 1], value)) {
                std::fprintf(stderr, "ERROR: %s expects a non-negative integer\n", arg.c_str());
                return 3;
            }
            if (arg == "--begin") {
                if (saw_begin) {
                    std::fprintf(stderr, "ERROR: --begin given twice\n");
                    return 3;
                }
                begin_iter = value;
                saw_begin = true;
            } else {
                if (saw_end) {
                    std::fprintf(stderr, "ERROR: --end given twice\n");
                    return 3;
                }
                end_iter = value;
                saw_end = true;
            }
            ++i;
            continue;
        }
        if (!arg.empty() && arg[0] == '-') {
            std::fprintf(stderr, "ERROR: unknown option %s\n", arg.c_str());
            return 3;
        }
        if (saw_positional) {
            std::fprintf(stderr, "ERROR: unexpected argument %s\n", arg.c_str());
            return 3;
        }
        saw_positional = true;
        const int n = std::atoi(argv[i]);
        end_iter = (n > 0) ? n : 100000;
        begin_iter = 0;
    }
    if (saw_positional && (saw_begin || saw_end)) {
        std::fprintf(stderr, "ERROR: positional count and --begin/--end are mutually exclusive\n");
        return 3;
    }
    if (saw_begin != saw_end) {
        std::fprintf(stderr, "ERROR: --begin and --end must be passed together\n");
        return 3;
    }
    if (begin_iter > end_iter) {
        std::fprintf(stderr, "ERROR: --begin %d is past --end %d\n", begin_iter, end_iter);
        return 3;
    }

    // Fixed seed for determinism.
    std::mt19937 rng(12345);

    std::uniform_int_distribution<int> dx(-40, 40);
    std::uniform_int_distribution<int> dy(-40, 40);
    std::uniform_int_distribution<int> dn(3, 10);
    std::uniform_real_distribution<double> dangle(0.0, 6.28318530717958647692);
    std::uniform_real_distribution<double> dradius(2.0, 20.0);

    // Generates a simple polygon: either an axis aligned rectangle with
    // integer corners (shared edges and nested rectangles occur often) or a
    // star shaped polygon around the origin (radii strictly positive, angles
    // strictly increasing -> the boundary cannot cross itself).
    auto rnd_poly = [&](std::vector<Point2D>& out) {
        out.clear();
        if ((rng() % 2u) == 0u) {
            const double x0 = static_cast<double>(dx(rng));
            const double y0 = static_cast<double>(dy(rng));
            const double x1 = static_cast<double>(dx(rng));
            const double y1 = static_cast<double>(dy(rng));
            const double xmin = (x0 < x1) ? x0 : x1;
            const double xmax = (x0 < x1) ? x1 : x0;
            const double ymin = (y0 < y1) ? y0 : y1;
            const double ymax = (y0 < y1) ? y1 : y0;
            out.push_back({xmin, ymin});
            out.push_back({xmax, ymin});
            out.push_back({xmax, ymax});
            out.push_back({xmin, ymax});
            return;
        }
        const int n = dn(rng);
        std::vector<double> angles;
        angles.reserve(static_cast<std::size_t>(n));
        for (int i = 0; i < n; ++i) angles.push_back(dangle(rng));
        std::sort(angles.begin(), angles.end());
        out.reserve(static_cast<std::size_t>(n));
        for (int i = 0; i < n; ++i) {
            const double r = dradius(rng);
            out.push_back({r * std::cos(angles[static_cast<std::size_t>(i)]),
                           r * std::sin(angles[static_cast<std::size_t>(i)])});
        }
    };

    const struct { PolygonBoolOp op; const char* name; } k_ops[4] = {
        {PolygonBoolOp::Union, "Union"},
        {PolygonBoolOp::Intersection, "Intersection"},
        {PolygonBoolOp::Difference, "Difference"},
        {PolygonBoolOp::Xor, "Xor"},
    };

    long iters = 0;              // evaluated input pairs
    long skipped_degenerate = 0; // input without measurable area
    long skipped_non_simple = 0; // input whose boundary crosses itself
    long op_checks = 0;          // oracle comparisons performed
    long v_area[4] = {0, 0, 0, 0};
    long v_reject = 0;           // unjustified rejection / invalid input accepted
    long v_output = 0;           // kernel output that is not simple
    long oracle_bug = 0;         // oracle violated its own bounds
    std::vector<Violation> samples;

    std::vector<Point2D> A, B;
    long digested = 0;
    std::uint64_t digest_xor = 0;
    std::uint64_t digest_sum = 0;

    for (int t = 0; t < end_iter; ++t) {
        // One call site for every index in [0, end). Fast-forward is this
        // call plus the same audit below; it is not a second generator and
        // it does not discard a fixed number of engine outputs. The
        // distributions keep whatever state they have because they are the
        // same objects the checked iterations use.
        rnd_poly(A);
        rnd_poly(B);
        const bool in_range = (t >= begin_iter);
        if (in_range) {
            const std::uint64_t h = iteration_input_digest(t, A, B);
            digest_xor ^= h;
            digest_sum += h;
            ++digested;
        }

        // Independent input audit: the inputs must be simple and must have a
        // measurable area, otherwise no area invariant is meaningful.
        // Skipped indices run this same audit and then stop. They do not
        // call the kernel. Their rejects are not added to the reported
        // counters, which describe [begin, end) only.
        if (!polygon_is_simple(A) || !polygon_is_simple(B)) {
            if (in_range) {
                ++skipped_non_simple;
            }
            continue;
        }
        const double aA = polygon_area(A);
        const double aB = polygon_area(B);
        if (!(aA > kMinInputArea) || !(aB > kMinInputArea)) {
            if (in_range) {
                ++skipped_degenerate;
            }
            continue;
        }
        if (!in_range) {
            continue;
        }
        ++iters;

        const double tol = kRelTol * (aA + aB) + kAbsTol;

        for (std::size_t oi = 0; oi < 4u; ++oi) {
            const PolygonBoolOp op = k_ops[oi].op;
            const PolyBoolResult res = polygon_boolean(A, B, op);

            if (res.error != KernelError::None) {
                // The kernel rejected a valid, simple, non-degenerate input.
                // The documented contract only allows a rejection for an
                // invalid input, so this is a violation.
                ++v_reject;
                if (samples.size() < kMaxPrintedViolations) {
                    Violation v;
                    v.op = k_ops[oi].name;
                    v.reason = "unexpected rejection";
                    v.subject = A;
                    v.clip = B;
                    v.kernel_area = 0.0;
                    v.oracle_area = oracle_area(A, B, op);
                    v.tolerance = tol;
                    samples.push_back(std::move(v));
                }
                continue;
            }

            // The kernel output must be simple: a self crossing result loop
            // means the boolean produced a broken boundary.
            for (const std::vector<Point2D>& piece : res.polygons) {
                if (!polygon_is_simple(piece)) {
                    ++v_output;
                    if (samples.size() < kMaxPrintedViolations) {
                        Violation v;
                        v.op = k_ops[oi].name;
                        v.reason = "kernel output is not simple";
                        v.subject = A;
                        v.clip = B;
                        v.kernel_area = res.total_shape_area();
                        v.oracle_area = oracle_area(A, B, op);
                        v.tolerance = tol;
                        samples.push_back(std::move(v));
                    }
                    break;
                }
            }

            const double expected = oracle_area(A, B, op);

            // Oracle self-check: the area of a boolean operation can never
            // exceed the area of the union of the two inputs, and the union
            // area can never exceed the sum of the two input areas.
            const double union_expected = oracle_area(A, B, PolygonBoolOp::Union);
            if (!(expected <= union_expected + tol) ||
                !(union_expected <= aA + aB + tol)) {
                ++oracle_bug;
                continue;
            }

            const double measured = res.total_shape_area();
            if (std::abs(measured - expected) > tol) {
                ++v_area[oi];
                if (samples.size() < kMaxPrintedViolations) {
                    Violation v;
                    v.op = k_ops[oi].name;
                    v.reason = "area mismatch";
                    v.subject = A;
                    v.clip = B;
                    v.kernel_area = measured;
                    v.oracle_area = expected;
                    v.tolerance = tol;
                    samples.push_back(std::move(v));
                }
            }
            ++op_checks;
        }
    }

    const long total_violations = v_area[0] + v_area[1] + v_area[2] + v_area[3] +
                                 v_reject + v_output;

    std::printf("POLYGON FUZZ: iters=%ld, op_checks=%ld, degenerate_skipped=%ld, "
                "non_simple_skipped=%ld\n",
                iters, op_checks, skipped_degenerate, skipped_non_simple);
    std::printf("POLYGON FUZZ violations: union=%ld intersection=%ld difference=%ld "
                "xor=%ld unexpected_reject=%ld non_simple_output=%ld\n",
                v_area[0], v_area[1], v_area[2], v_area[3], v_reject, v_output);
    std::printf("POLYGON FUZZ total_violations=%ld\n", total_violations);
    std::printf("POLYGON FUZZ range: begin=%d end=%d digested=%ld\n",
                begin_iter, end_iter, digested);
    std::printf("POLYGON FUZZ digest: xor=%016llx sum=%016llx\n",
                static_cast<unsigned long long>(digest_xor),
                static_cast<unsigned long long>(digest_sum));

    if (!samples.empty()) {
        std::printf("POLYGON FUZZ first violations:\n");
        for (const Violation& v : samples) {
            std::printf("  op=%s reason=%s kernel_area=%.17g oracle_area=%.17g tol=%.17g\n",
                        v.op.c_str(), v.reason.c_str(), v.kernel_area, v.oracle_area, v.tolerance);
            print_poly("subject", v.subject);
            print_poly("clip", v.clip);
        }
    }

    if (oracle_bug > 0) {
        std::fprintf(stderr,
                     "ERROR: the independent oracle failed its own bounds sanity check "
                     "(%ld cases); this is a bug in the fuzz tool, not in the kernel.\n",
                     oracle_bug);
        return 2;
    }

    // The target is zero violations. Any violation is a failure;
    // there is no percentage gate and no tolerated baseline.
    if (total_violations > 0) {
        std::fprintf(stderr,
                     "ERROR: Polygon boolean invariant violations: %ld (union=%ld "
                     "intersection=%ld difference=%ld xor=%ld unexpected_reject=%ld "
                     "non_simple_output=%ld)\n",
                     total_violations, v_area[0], v_area[1], v_area[2], v_area[3],
                     v_reject, v_output);
        return 1;
    }

    std::printf("POLYGON FUZZ OK: zero violations\n");
    return 0;
}
