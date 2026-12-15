#!/usr/bin/env python3
"""
Independent reference oracle for NSCAD kernel quantities (AGENTS.md Section 9,
EV:REFERENCE). 0 tokens. It never edits the repository and never reads, links or
copies kernel code: every value is derived here from its mathematical definition.

Arithmetic: inputs are taken as the exact binary64 values the kernel receives (a
decimal string or JSON number becomes its nearest double; hex floats such as
"0x1.8p+1" are exact) and converted to exact rationals (fractions.Fraction).
Rational quantities are exact. Square roots use integer square roots and pi uses an
integer Machin series, both carried to at least 256 guard bits. Only bulge_angles
needs mpmath (atan, atan2), run at 256 bits. A NaN or Inf anywhere in an input is
rejected: such an input has no reference value, and nothing is written.

Spec (JSON, pure ASCII; the NaN/Infinity tokens are rejected):
  {"cases": [{"op": "<op>", "id": "<optional label>", <op inputs>,
              "measured": {"<field>": "<kernel output as printed>", ...},
              "measured_from": "evidence/<file>:<line>",
              "tol": {"length": "1e-6", "area": "...", "angle": "...",
                      "ratio": "...", "ulp": 1}}]}
  A point is [x, y]. "measured", "measured_from" and "tol" are optional. Measured
  values are strings exactly as the kernel output printed them ("nan" and "inf" are
  allowed there and count as OUTSIDE). With measured_from, every measured string
  must appear in that line of that file (inside the evidence dir).

Operations (fields in brackets are the dimension used for "tol"):
  orient2d          a, b, c          value [area] = cross(b - a, c - a), sign
  distance          a, b             d [length]
  signed_area       points (n >= 3)  area [area], positive counter-clockwise
  segment_intersection  p1, p2, p3, p4   class (intersect, cross_outside,
                    parallel_disjoint, collinear_overlap, collinear_touch,
                    collinear_disjoint, degenerate_segment); x, y [length] and
                    t, u [ratio] for one point (p1 + t (p2 - p1) = p3 + u (p4 - p3));
                    overlap_t_lo, overlap_t_hi [ratio] for a collinear overlap
  segments_overlap  p1, p2, p3, p4   collinear, overlap (closed intervals, exact),
                    dist3, dist4 [length] (distance of p3, p4 to the line p1 p2),
                    t3, t4 [ratio] (positions along p1 p2), overlap_length [length]
  circle_circle     c1, r1, c2, r2 (radii >= 0)   class, count, d [length],
                    h2 [area] (squared half distance between the hits, exact),
                    h [length], left_x, left_y, right_x, right_y [length] (hits
                    left and right of the direction c1 -> c2)
  bulge_arc         p1, p2, bulge    class (arc, straight, degenerate), direction
                    (ccw for bulge > 0), chord, sagitta, radius [length], center_x,
                    center_y, arc_mid_x, arc_mid_y [length] (exact rationals; DXF
                    definition bulge = 2 sagitta / chord, positive = counter-clockwise)
  bulge_angles      p1, p2, bulge    sweep = 4 atan(bulge) [angle], start_angle,
                    end_angle [angle] (direction of p1, p2 from the center, in
                    [0, 2 pi)), arc_length [length]   (needs mpmath)
  normalize_angle   x                mod_2pi [angle] (x mod the true 2 pi, in
                    [0, 2 pi)), mod_double_2pi [angle] (x mod the double nearest
                    2 pi, exact)
  offset_edges_miter  points (n >= 3), distances (exactly n)   v<i>_x, v<i>_y
                    [length]: vertex i is the exact intersection of the shifted
                    lines of edge i-1 and edge i (edge i runs from point i to the
                    next); a positive distance moves an edge along the left normal
                    of the counter-clockwise ring (inward for either winding). No
                    miter limit is applied. A distance list of another length is
                    rejected; v<i> is "parallel" when the two edges are parallel.

Written into --evidence-dir (pure ASCII, never overwritten: <name>-2, <name>-3, ...):
  <name>.ref.txt        header, one line per case input and per output field, with
                        ref value, measured value, abs and rel difference, ULP
                        distance and the tolerance verdict (cite these lines as
                        EV:REFERENCE evidence/<name>.ref.txt:<line>)
  src/<name>.ref.json   copy of the spec

Usage:
  python3 scripts/ref_oracle.py --spec FILE.json --evidence-dir DIR [--name NAME] [--root DIR]
  python3 scripts/ref_oracle.py --list-ops

Exit codes: 0 = written, no OUTSIDE or MISMATCH; 1 = written, some field OUTSIDE its
tolerance or MISMATCH; 2 = usage or rejected input (NaN, Inf, bad spec), nothing
written; 3 = mpmath needed (bulge_angles) but not installed, nothing written.
"""

from __future__ import annotations

import argparse
import json
import math
import re
import struct
import sys
from dataclasses import dataclass
from fractions import Fraction
from pathlib import Path
from typing import Any

sys.path.insert(0, str(Path(__file__).resolve().parent))

from evidence_lib import (EXIT_FAIL, EXIT_OK, EXIT_USAGE, EvidenceError, ascii_text,  # noqa: E402
                          check_name, check_utf8_text, free_name, sha256_file, write_new)
from nscad_wiki_lib import DEFAULT_ROOT  # noqa: E402

EXIT_DEPENDENCY = 3
GUARD_BITS = 256
HP_DIGITS = 40
DIMS = ("length", "area", "angle", "ratio")
TOL_KEYS = DIMS + ("ulp",)
OPS = ("orient2d", "distance", "signed_area", "segment_intersection", "segments_overlap",
       "circle_circle", "bulge_arc", "bulge_angles", "normalize_angle", "offset_edges_miter")
OP_INPUTS = {
    "orient2d": ("a", "b", "c"),
    "distance": ("a", "b"),
    "signed_area": ("points",),
    "segment_intersection": ("p1", "p2", "p3", "p4"),
    "segments_overlap": ("p1", "p2", "p3", "p4"),
    "circle_circle": ("c1", "r1", "c2", "r2"),
    "bulge_arc": ("p1", "p2", "bulge"),
    "bulge_angles": ("p1", "p2", "bulge"),
    "normalize_angle": ("x",),
    "offset_edges_miter": ("points", "distances"),
}
CASE_KEYS = ("op", "id", "measured", "measured_from", "tol")
ID_RE = re.compile(r"^[A-Za-z0-9_.:-]{1,64}$")
FROM_RE = re.compile(r"^evidence/([A-Za-z0-9_.-]+(?:/[A-Za-z0-9_.-]+)*):([0-9]+)$")


# ---------------------------------------------------------------------------
# Exact numbers
# ---------------------------------------------------------------------------

@dataclass
class Num:
    value: Fraction
    exact: bool
    dim: str


def reject(where: str, msg: str) -> EvidenceError:
    return EvidenceError(f"{where}: {msg}", EXIT_USAGE)


def to_double(value: Any, where: str) -> float:
    """The binary64 value the kernel receives; NaN and Inf are rejected."""
    if isinstance(value, bool) or not isinstance(value, (int, float, str)):
        raise reject(where, "expected a number or a numeric string")
    if isinstance(value, str):
        s = value.strip()
        try:
            x = float.fromhex(s) if s.lstrip("+-").lower().startswith("0x") else float(s)
        except (ValueError, OverflowError):
            raise reject(where, f"not a number: {value!r}") from None
    elif isinstance(value, int):
        try:
            x = float(value)
        except OverflowError:
            raise reject(where, f"integer {value} is outside the double range") from None
        if Fraction(x) != value:
            raise reject(where, f"integer {value} is not exactly a double; write it as a string")
    else:
        x = value
    if not math.isfinite(x):
        raise reject(where, f"non-finite input {value!r} is rejected (no reference value exists)")
    return x


def q_of(value: Any, where: str) -> Fraction:
    return Fraction(to_double(value, where))


def point_of(value: Any, where: str) -> tuple[Fraction, Fraction]:
    if not isinstance(value, list) or len(value) != 2:
        raise reject(where, "a point is [x, y]")
    return q_of(value[0], where + ".x"), q_of(value[1], where + ".y")


def points_of(value: Any, where: str, minimum: int) -> list[tuple[Fraction, Fraction]]:
    if not isinstance(value, list) or len(value) < minimum:
        raise reject(where, f"expected a list of at least {minimum} points")
    return [point_of(p, f"{where}[{i}]") for i, p in enumerate(value)]


def sqrt_q(q: Fraction) -> tuple[Fraction, bool]:
    """Square root of q >= 0: exact when q is a rational square, else at least GUARD_BITS bits."""
    if q < 0:
        raise ValueError("sqrt of a negative value")
    if q == 0:
        return Fraction(0), True
    num, den = q.numerator, q.denominator
    rn, rd = math.isqrt(num), math.isqrt(den)
    if rn * rn == num and rd * rd == den:
        return Fraction(rn, rd), True
    prod = num * den
    k = max(0, GUARD_BITS + 8 - prod.bit_length() // 2)
    return Fraction(math.isqrt(prod << (2 * k)), den << k), False


def pi_q(bits: int) -> Fraction:
    """pi from Machin's formula in integer arithmetic, error below 2**-bits."""
    guard = bits + 32
    one = 1 << guard

    def arctan_inv(x: int) -> int:
        term = one // x
        total = term
        x2 = x * x
        n = 1
        sign = -1
        while term:
            term //= x2
            n += 2
            total += sign * (term // n)
            sign = -sign
        return total

    return Fraction(4 * (4 * arctan_inv(5) - arctan_inv(239)), one)


def dec(q: Fraction, digits: int = HP_DIGITS) -> str:
    """q in scientific notation with the given number of significant digits (round half even)."""
    if q == 0:
        return "0"
    sign = "-" if q < 0 else ""
    q = abs(q)
    e = len(str(q.numerator)) - len(str(q.denominator))
    if q < Fraction(10) ** e:
        e -= 1
    elif q >= Fraction(10) ** (e + 1):
        e += 1
    n = round(q / Fraction(10) ** (e - digits + 1))
    if n >= 10 ** digits:
        n //= 10
        e += 1
    s = str(n)
    return f"{sign}{s[0]}.{s[1:]}e{e:+d}"


def nearest_double(q: Fraction) -> float | None:
    try:
        return float(q)
    except OverflowError:
        return None


def ordered(x: float) -> int:
    i = struct.unpack("<q", struct.pack("<d", x))[0]
    return i if i >= 0 else -(i & 0x7FFFFFFFFFFFFFFF)


def cross(ax: Fraction, ay: Fraction, bx: Fraction, by: Fraction) -> Fraction:
    return ax * by - ay * bx


def solve2(a11: Fraction, a12: Fraction, a21: Fraction, a22: Fraction,
           b1: Fraction, b2: Fraction) -> tuple[Fraction, Fraction] | None:
    """Gaussian elimination with row pivoting on exact rationals; None when singular."""
    if a11 == 0 and a21 == 0:
        return None
    if a11 == 0:
        a11, a12, b1, a21, a22, b2 = a21, a22, b2, a11, a12, b1
    f = a21 / a11
    a22 -= f * a12
    b2 -= f * b1
    if a22 == 0:
        return None
    y = b2 / a22
    return (b1 - a12 * y) / a11, y


# ---------------------------------------------------------------------------
# Operations: each returns an ordered list of (field, Num | str)
# ---------------------------------------------------------------------------

Fields = list[tuple[str, Any]]


def op_orient2d(c: dict[str, Any], w: str) -> Fields:
    (ax, ay), (bx, by), (cx, cy) = (point_of(c[k], f"{w}.{k}") for k in ("a", "b", "c"))
    v = cross(bx - ax, by - ay, cx - ax, cy - ay)
    return [("value", Num(v, True, "area")), ("sign", str((v > 0) - (v < 0)))]


def op_distance(c: dict[str, Any], w: str) -> Fields:
    (ax, ay), (bx, by) = point_of(c["a"], w + ".a"), point_of(c["b"], w + ".b")
    d, ex = sqrt_q((bx - ax) ** 2 + (by - ay) ** 2)
    return [("d", Num(d, ex, "length"))]


def ring_area2(pts: list[tuple[Fraction, Fraction]]) -> Fraction:
    n = len(pts)
    return sum((cross(pts[i][0], pts[i][1], pts[(i + 1) % n][0], pts[(i + 1) % n][1]) for i in range(n)),
               Fraction(0))


def op_signed_area(c: dict[str, Any], w: str) -> Fields:
    pts = points_of(c["points"], w + ".points", 3)
    return [("area", Num(ring_area2(pts) / 2, True, "area"))]


def along(px: Fraction, py: Fraction, ox: Fraction, oy: Fraction, dx: Fraction, dy: Fraction) -> Fraction:
    """Parameter of the projection of p on the line o + t d."""
    return ((px - ox) * dx + (py - oy) * dy) / (dx * dx + dy * dy)


def op_segment_intersection(c: dict[str, Any], w: str) -> Fields:
    (x1, y1), (x2, y2), (x3, y3), (x4, y4) = (point_of(c[k], f"{w}.{k}") for k in ("p1", "p2", "p3", "p4"))
    d1x, d1y, d2x, d2y = x2 - x1, y2 - y1, x4 - x3, y4 - y3
    if (d1x == 0 and d1y == 0) or (d2x == 0 and d2y == 0):
        return [("class", "degenerate_segment")]
    sol = solve2(d1x, -d2x, d1y, -d2y, x3 - x1, y3 - y1)
    if sol is None:
        if cross(d1x, d1y, x3 - x1, y3 - y1) != 0:
            return [("class", "parallel_disjoint")]
        t3, t4 = along(x3, y3, x1, y1, d1x, d1y), along(x4, y4, x1, y1, d1x, d1y)
        lo, hi = max(Fraction(0), min(t3, t4)), min(Fraction(1), max(t3, t4))
        if lo > hi:
            return [("class", "collinear_disjoint")]
        if lo == hi:
            return [("class", "collinear_touch"), ("x", Num(x1 + d1x * lo, True, "length")),
                    ("y", Num(y1 + d1y * lo, True, "length"))]
        return [("class", "collinear_overlap"), ("overlap_t_lo", Num(lo, True, "ratio")),
                ("overlap_t_hi", Num(hi, True, "ratio"))]
    t, u = sol
    inside = 0 <= t <= 1 and 0 <= u <= 1
    return [("class", "intersect" if inside else "cross_outside"),
            ("x", Num(x1 + d1x * t, True, "length")), ("y", Num(y1 + d1y * t, True, "length")),
            ("t", Num(t, True, "ratio")), ("u", Num(u, True, "ratio"))]


def op_segments_overlap(c: dict[str, Any], w: str) -> Fields:
    (x1, y1), (x2, y2), (x3, y3), (x4, y4) = (point_of(c[k], f"{w}.{k}") for k in ("p1", "p2", "p3", "p4"))
    d1x, d1y = x2 - x1, y2 - y1
    if (d1x == 0 and d1y == 0) or (x4 == x3 and y4 == y3):
        return [("class", "degenerate_segment")]
    len_sq = d1x * d1x + d1y * d1y
    length, len_exact = sqrt_q(len_sq)
    c3, c4 = cross(d1x, d1y, x3 - x1, y3 - y1), cross(d1x, d1y, x4 - x1, y4 - y1)
    t3, t4 = along(x3, y3, x1, y1, d1x, d1y), along(x4, y4, x1, y1, d1x, d1y)
    collinear = c3 == 0 and c4 == 0
    lo, hi = max(Fraction(0), min(t3, t4)), min(Fraction(1), max(t3, t4))
    overlap = collinear and lo <= hi
    olen = (hi - lo) * length if overlap else Fraction(0)
    return [("collinear", "true" if collinear else "false"), ("overlap", "true" if overlap else "false"),
            ("dist3", Num(abs(c3) / length, len_exact or c3 == 0, "length")),
            ("dist4", Num(abs(c4) / length, len_exact or c4 == 0, "length")),
            ("t3", Num(t3, True, "ratio")), ("t4", Num(t4, True, "ratio")),
            ("overlap_length", Num(olen, len_exact or olen == 0, "length"))]


def op_circle_circle(c: dict[str, Any], w: str) -> Fields:
    (ax, ay), (bx, by) = point_of(c["c1"], w + ".c1"), point_of(c["c2"], w + ".c2")
    r1, r2 = q_of(c["r1"], w + ".r1"), q_of(c["r2"], w + ".r2")
    if r1 < 0 or r2 < 0:
        raise reject(w, "a negative radius has no circle")
    dx, dy = bx - ax, by - ay
    d_sq = dx * dx + dy * dy
    d, d_exact = sqrt_q(d_sq)
    if d_sq == 0:
        return [("class", "coincident" if r1 == r2 else "concentric"), ("count", "0"),
                ("d", Num(Fraction(0), True, "length"))]
    # Radical line |p - c1|^2 - r1^2 = |p - c2|^2 - r2^2 meets the centre line at c1 + lam (c2 - c1).
    lam = (d_sq + r1 * r1 - r2 * r2) / (2 * d_sq)
    fx, fy = ax + lam * dx, ay + lam * dy
    h2 = r1 * r1 - lam * lam * d_sq
    out: Fields = [("class", "two_points" if h2 > 0 else ("tangent" if h2 == 0 else "no_intersection")),
                   ("count", "2" if h2 > 0 else ("1" if h2 == 0 else "0")),
                   ("d", Num(d, d_exact, "length")), ("h2", Num(h2, True, "area"))]
    if h2 < 0:
        return out
    h, h_exact = sqrt_q(h2)
    s, s_exact = sqrt_q(h2 / d_sq)          # h / d: the left unit normal times h is (-dy, dx) * s
    out.append(("h", Num(h, h_exact, "length")))
    out += [("left_x", Num(fx - dy * s, s_exact, "length")), ("left_y", Num(fy + dx * s, s_exact, "length")),
            ("right_x", Num(fx + dy * s, s_exact, "length")), ("right_y", Num(fy - dx * s, s_exact, "length"))]
    return out


def bulge_geometry(c: dict[str, Any], w: str) -> tuple[Fields, dict[str, Fraction] | None]:
    (x1, y1), (x2, y2) = point_of(c["p1"], w + ".p1"), point_of(c["p2"], w + ".p2")
    b = q_of(c["bulge"], w + ".bulge")
    vx, vy = x2 - x1, y2 - y1
    if b == 0:
        return [("class", "straight")], None
    if vx == 0 and vy == 0:
        return [("class", "degenerate")], None
    chord, ch_exact = sqrt_q(vx * vx + vy * vy)
    ab = abs(b)
    s_over_c = ab / 2                              # bulge = 2 sagitta / chord
    r_over_c = (Fraction(1, 4) + s_over_c * s_over_c) / (2 * s_over_c)   # (c/2)^2 = s (2R - s)
    # Unit normal from the chord towards the arc, times the chord length: a positive (counter-clockwise)
    # bulge has its arc on the right of p1 -> p2.
    wx, wy = (vy, -vx) if b > 0 else (-vy, vx)
    mx, my = (x1 + x2) / 2, (y1 + y2) / 2
    ax, ay = mx + wx * s_over_c, my + wy * s_over_c
    cx, cy = ax - wx * r_over_c, ay - wy * r_over_c
    fields: Fields = [("class", "arc"), ("direction", "ccw" if b > 0 else "cw"),
                      ("chord", Num(chord, ch_exact, "length")),
                      ("sagitta", Num(chord * s_over_c, ch_exact, "length")),
                      ("radius", Num(chord * r_over_c, ch_exact, "length")),
                      ("center_x", Num(cx, True, "length")), ("center_y", Num(cy, True, "length")),
                      ("arc_mid_x", Num(ax, True, "length")), ("arc_mid_y", Num(ay, True, "length"))]
    return fields, {"x1": x1, "y1": y1, "x2": x2, "y2": y2, "b": b, "cx": cx, "cy": cy,
                    "radius": chord * r_over_c}


def op_bulge_arc(c: dict[str, Any], w: str) -> Fields:
    return bulge_geometry(c, w)[0]


def mp_to_q(x: Any) -> Fraction:
    man, exp = x.man_exp
    return Fraction(int(man)) * (Fraction(2) ** int(exp))


def op_bulge_angles(c: dict[str, Any], w: str) -> Fields:
    fields, g = bulge_geometry(c, w)
    if g is None:
        return fields[:1]
    import mpmath  # noqa: PLC0415 - checked before any case runs
    with mpmath.workprec(GUARD_BITS):
        def mq(q: Fraction) -> Any:
            return mpmath.mpf(q.numerator) / q.denominator

        two_pi = 2 * mpmath.pi

        def direction(px: Fraction, py: Fraction) -> Any:
            a = mpmath.atan2(mq(py - g["cy"]), mq(px - g["cx"]))
            return a + two_pi if a < 0 else a

        sweep = 4 * mpmath.atan(mq(g["b"]))
        start, end = direction(g["x1"], g["y1"]), direction(g["x2"], g["y2"])
        length = mq(g["radius"]) * abs(sweep)
        return [("class", "arc"), ("sweep", Num(mp_to_q(sweep), False, "angle")),
                ("start_angle", Num(mp_to_q(start), False, "angle")),
                ("end_angle", Num(mp_to_q(end), False, "angle")),
                ("arc_length", Num(mp_to_q(length), False, "length"))]


def op_normalize_angle(c: dict[str, Any], w: str) -> Fields:
    x = q_of(c["x"], w + ".x")
    bits = GUARD_BITS + max(0, abs(x).numerator.bit_length() - abs(x).denominator.bit_length())
    two_pi = 2 * pi_q(bits)
    r = x - math.floor(x / two_pi) * two_pi
    two_pi_d = Fraction(float(2 * pi_q(GUARD_BITS)))
    rd = x - math.floor(x / two_pi_d) * two_pi_d
    return [("mod_2pi", Num(r, x == 0, "angle")), ("mod_double_2pi", Num(rd, True, "angle"))]


def unit_normal_times(ex: Fraction, ey: Fraction, left: bool, d: Fraction) -> tuple[Fraction, Fraction]:
    length, _ = sqrt_q(ex * ex + ey * ey)
    nx, ny = (-ey, ex) if left else (ey, -ex)
    return nx * d / length, ny * d / length


def op_offset_edges_miter(c: dict[str, Any], w: str) -> Fields:
    pts = points_of(c["points"], w + ".points", 3)
    n = len(pts)
    dist_in = c["distances"]
    if not isinstance(dist_in, list) or len(dist_in) != n:
        got = len(dist_in) if isinstance(dist_in, list) else "no list"
        raise reject(w + ".distances", f"must have exactly n = {n} values (one per edge); got {got}")
    dists = [q_of(v, f"{w}.distances[{i}]") for i, v in enumerate(dist_in)]
    area2 = ring_area2(pts)
    if area2 == 0:
        raise reject(w + ".points", "the ring has zero signed area (no inside)")
    edges = []
    for i in range(n):
        (px, py), (qx, qy) = pts[i], pts[(i + 1) % n]
        if px == qx and py == qy:
            raise reject(w + ".points", f"edge {i} has zero length")
        sx, sy = unit_normal_times(qx - px, qy - py, area2 > 0, dists[i])
        edges.append((px + sx, py + sy, qx - px, qy - py))
    out: Fields = []
    for i in range(n):
        ax, ay, adx, ady = edges[i - 1]
        bx, by, bdx, bdy = edges[i]
        sol = solve2(adx, -bdx, ady, -bdy, bx - ax, by - ay)
        if sol is None:
            out.append((f"v{i}", "parallel"))
            continue
        t = sol[0]
        exact = all(dd == 0 for dd in (dists[i - 1], dists[i]))
        out += [(f"v{i}_x", Num(ax + adx * t, exact, "length")), (f"v{i}_y", Num(ay + ady * t, exact, "length"))]
    return out


OP_FUNCS = {
    "orient2d": op_orient2d, "distance": op_distance, "signed_area": op_signed_area,
    "segment_intersection": op_segment_intersection, "segments_overlap": op_segments_overlap,
    "circle_circle": op_circle_circle, "bulge_arc": op_bulge_arc, "bulge_angles": op_bulge_angles,
    "normalize_angle": op_normalize_angle, "offset_edges_miter": op_offset_edges_miter,
}


# ---------------------------------------------------------------------------
# Spec, comparison, output
# ---------------------------------------------------------------------------

def reject_constant(token: str) -> Any:
    raise ValueError(f"JSON token {token} is rejected (NaN and Inf have no reference value)")


def load_spec(path: Path) -> tuple[bytes, list[dict[str, Any]]]:
    raw = path.read_bytes()
    if any(b > 0x7E or (b < 0x20 and b not in (0x09, 0x0A, 0x0D)) for b in raw):
        raise EvidenceError(f"{path}: the spec must be pure ASCII", EXIT_USAGE)
    try:
        data = json.loads(raw.decode("ascii"), parse_constant=reject_constant)
    except ValueError as exc:
        raise EvidenceError(f"{path}: {exc}", EXIT_USAGE) from None
    if not isinstance(data, dict) or set(data) != {"cases"} or not isinstance(data["cases"], list) \
            or not data["cases"]:
        raise EvidenceError(f"{path}: expected {{\"cases\": [ ... ]}} with at least one case", EXIT_USAGE)
    cases = data["cases"]
    for i, c in enumerate(cases, start=1):
        w = f"case {i}"
        if not isinstance(c, dict) or c.get("op") not in OPS:
            raise reject(w, "op must be one of " + ", ".join(OPS))
        need = OP_INPUTS[c["op"]]
        unknown = sorted(set(c) - set(need) - set(CASE_KEYS))
        missing = [k for k in need if k not in c]
        if unknown or missing:
            raise reject(w, "unknown key(s) " + ", ".join(unknown) if unknown else
                         "missing input(s) " + ", ".join(missing))
        if "id" in c and (not isinstance(c["id"], str) or not ID_RE.match(c["id"])):
            raise reject(w, f"id must match {ID_RE.pattern}")
        meas = c.get("measured", {})
        if not isinstance(meas, dict) or any(not isinstance(v, str) for v in meas.values()):
            raise reject(w, "measured must map field names to strings as the kernel printed them")
        tol = c.get("tol", {})
        if not isinstance(tol, dict) or any(k not in TOL_KEYS for k in tol):
            raise reject(w, "tol keys must be among " + ", ".join(TOL_KEYS))
        if "measured_from" in c and (not isinstance(c["measured_from"], str) or not meas):
            raise reject(w, "measured_from needs a string and measured values")
    return raw, cases


def parse_tol(tol: dict[str, Any], w: str) -> dict[str, Fraction]:
    out: dict[str, Fraction] = {}
    for k, v in tol.items():
        q = q_of(v, f"{w}.tol.{k}")
        if q < 0 or (k == "ulp" and q.denominator != 1):
            raise reject(f"{w}.tol.{k}", "must be non-negative" + (" and an integer" if k == "ulp" else ""))
        out[k] = q
    return out


def check_from(evidence_dir: Path, spec: str, meas: dict[str, str], w: str) -> str:
    m = FROM_RE.match(spec)
    if not m or ".." in m.group(1).split("/"):
        raise reject(w, "measured_from must be evidence/<file>:<line>")
    path = evidence_dir / m.group(1)
    if not path.is_file():
        raise reject(w, f"measured_from file {spec} not found")
    lines = path.read_text(encoding="utf-8", errors="replace").splitlines()
    lno = int(m.group(2))
    if not 1 <= lno <= len(lines):
        raise reject(w, f"measured_from line {lno} out of range ({len(lines)} lines)")
    for field, val in meas.items():
        pat = r"(?<![0-9A-Za-z_.+-])" + re.escape(val.strip()) + r"(?![0-9A-Za-z_.])"
        if not re.search(pat, lines[lno - 1]):
            raise reject(w, f"measured {field} = {val!r} does not appear in {spec}")
    return f"{spec} (every measured value found in that line)"


def fmt_ref(n: Num) -> str:
    d = nearest_double(n.value)
    shown = repr(d) if d is not None else "out-of-double-range"
    return f"ref {shown} ~ {dec(n.value)} ({'exact' if n.exact else f'{GUARD_BITS}-bit'})"


def compare(field: str, ref: Any, meas: str | None, tol: dict[str, Fraction]) -> tuple[str, str]:
    """(line text after the field name, verdict) for one output field."""
    if isinstance(ref, str):
        if meas is None:
            return f"ref {ref}", ""
        verdict = "MATCH" if meas.strip() == ref else "MISMATCH"
        return f"ref {ref} | measured {meas.strip()} -> {verdict}", verdict
    text = f"[{ref.dim}]: {fmt_ref(ref)}"
    if meas is None:
        return text, ""
    try:
        m = float.fromhex(meas.strip()) if meas.strip().lstrip("+-").lower().startswith("0x") else float(meas)
    except ValueError:
        raise EvidenceError(f"measured {field} = {meas!r} is not a number", EXIT_USAGE) from None
    if not math.isfinite(m):
        return text + f" | measured {meas.strip()} -> OUTSIDE (non-finite measured value)", "OUTSIDE"
    diff = abs(Fraction(m) - ref.value)
    rel = dec(diff / abs(ref.value), 6) if ref.value != 0 else ("0" if diff == 0 else "n/a (ref is 0)")
    refd = nearest_double(ref.value)
    ulp = str(abs(ordered(m) - ordered(refd))) if refd is not None else "n/a"
    text += f" | measured {meas.strip()} | abs {dec(diff, 6)} | rel {rel} | ulp {ulp}"
    checks = []
    if ref.dim in tol:
        checks.append((f"{ref.dim}<={dec(tol[ref.dim], 6)}", diff <= tol[ref.dim]))
    if "ulp" in tol and refd is not None:
        checks.append((f"ulp<={tol['ulp']}", int(ulp) <= tol["ulp"]))
    if not checks:
        return text + " | tol none given", ""
    verdict = "WITHIN" if all(ok for _, ok in checks) else "OUTSIDE"
    return text + " | tol " + ", ".join(t for t, _ in checks) + f" -> {verdict}", verdict


def fmt_input(v: Any) -> str:
    if isinstance(v, list):
        return "[" + ", ".join(fmt_input(x) for x in v) + "]"
    return repr(to_double(v, "input"))


def mpmath_version() -> str | None:
    try:
        import mpmath  # noqa: PLC0415
    except ImportError:
        return None
    return str(mpmath.__version__)


def build(cases: list[dict[str, Any]], evidence_dir: Path) -> tuple[list[str], dict[str, int]]:
    lines: list[str] = []
    counts = {"WITHIN": 0, "OUTSIDE": 0, "MATCH": 0, "MISMATCH": 0}
    for i, c in enumerate(cases, start=1):
        w = f"case {i}"
        label = f" id={c['id']}" if "id" in c else ""
        inputs = " ".join(f"{k}={fmt_input(c[k])}" for k in OP_INPUTS[c["op"]])
        lines.append(f"case {i}{label} op={c['op']} input: {inputs}")
        tol = parse_tol(c.get("tol", {}), w)
        meas = dict(c.get("measured", {}))
        if "measured_from" in c:
            lines.append(f"case {i} measured_from: " + check_from(evidence_dir, c["measured_from"], meas, w))
        fields = OP_FUNCS[c["op"]](c, w)
        names = [f for f, _ in fields]
        unknown = sorted(set(meas) - set(names))
        if unknown:
            raise reject(w, "measured names field(s) this case does not produce: " + ", ".join(unknown)
                         + " (produced: " + ", ".join(names) + ")")
        for field, ref in fields:
            text, verdict = compare(field, ref, meas.get(field), tol)
            lines.append(f"case {i} {field} {text}")
            if verdict:
                counts[verdict] += 1
    return lines, counts


def main() -> int:
    ap = argparse.ArgumentParser(description="Independent reference values for NSCAD kernel quantities (EV:REFERENCE).")
    ap.add_argument("--spec", metavar="FILE", help="JSON spec of the cases (see the module docstring)")
    ap.add_argument("--evidence-dir", metavar="DIR", help="Where the evidence text files go")
    ap.add_argument("--name", help="Evidence base name (default: spec file stem)")
    ap.add_argument("--root", default=str(DEFAULT_ROOT), help="Repository root (default: this repo)")
    ap.add_argument("--list-ops", action="store_true", help="Print the supported operations and their inputs")
    a = ap.parse_args()
    if a.list_ops:
        for op in OPS:
            print(f"{op}: " + ", ".join(OP_INPUTS[op]))
        return EXIT_OK
    if not a.spec or not a.evidence_dir:
        ap.print_usage(sys.stderr)
        return EXIT_USAGE
    root = Path(a.root).resolve()
    spec = Path(a.spec).resolve()
    evidence_dir = Path(a.evidence_dir).resolve()
    try:
        if evidence_dir == root / "nscad" or root / "nscad" in evidence_dir.parents:
            raise EvidenceError("the evidence dir must not be inside nscad/", EXIT_USAGE)
        if not spec.is_file():
            raise EvidenceError(f"spec {spec} not found", EXIT_USAGE)
        check_utf8_text(spec)
        name = a.name or spec.stem
        check_name(name)
        raw, cases = load_spec(spec)
        mp_ver = mpmath_version()
        if any(c["op"] == "bulge_angles" for c in cases) and mp_ver is None:
            raise EvidenceError("bulge_angles needs mpmath, which is not installed (nothing written)",
                                EXIT_DEPENDENCY)
        body, counts = build(cases, evidence_dir)
    except EvidenceError as exc:
        print(f"Error: {exc}", file=sys.stderr)
        return exc.code
    stem = free_name(evidence_dir, name, ["{stem}.ref.txt", "src/{stem}.ref.json"])
    uses_mp = any(c["op"] == "bulge_angles" for c in cases)
    head = ["# NSCAD reference evidence (AGENTS.md Section 9, EV:REFERENCE)",
            "tool: scripts/ref_oracle.py",
            f"arithmetic: exact rationals; sqrt and pi to >= {GUARD_BITS} bits; "
            + (f"mpmath {mp_ver} at {GUARD_BITS} bits (bulge_angles)" if uses_mp else "mpmath not used"),
            f"input: spec {stem}.ref.json sha256={sha256_file(spec)}",
            "tolerances: length in kernel coordinate units, area in units^2, angle in rad, ratio unitless",
            "run: reference"]
    summary = (f"result: {len(cases)} case(s); {counts['WITHIN']} WITHIN, {counts['OUTSIDE']} OUTSIDE, "
               f"{counts['MATCH']} MATCH, {counts['MISMATCH']} MISMATCH")
    text = "\n".join(head + body + [summary, "--- end ---"]) + "\n"
    try:
        evidence_dir.mkdir(parents=True, exist_ok=True)
        write_new(evidence_dir / f"{stem}.ref.txt", ascii_text(text))
        dst = evidence_dir / "src" / f"{stem}.ref.json"
        if dst.exists():
            raise EvidenceError(f"refusing to overwrite {dst}", EXIT_USAGE)
        dst.parent.mkdir(parents=True, exist_ok=True)
        dst.write_bytes(raw)
    except EvidenceError as exc:
        print(f"Error: {exc}", file=sys.stderr)
        return exc.code
    print(summary)
    print(f"evidence: {evidence_dir}/{stem}.ref.txt, src/{stem}.ref.json")
    return EXIT_FAIL if counts["OUTSIDE"] or counts["MISMATCH"] else EXIT_OK


if __name__ == "__main__":
    sys.exit(main())
