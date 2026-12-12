"""Independent exact-arithmetic oracle for audits/mod-policy/c1d496b/internal.md.

Uses fractions.Fraction (exact rationals) and decimal.Decimal (60 digits).
float(Fraction) is correctly rounded (round-half-even) in CPython.
"""
import math
import struct
import sys
from decimal import Decimal, getcontext
from fractions import Fraction

getcontext().prec = 80


def bits(x):
    return struct.unpack("<Q", struct.pack("<d", x))[0]


def ulp_dist(a, b):
    def key(u):
        return (1 << 63) - (u & ((1 << 63) - 1)) if u >> 63 else u | (1 << 63)
    return abs(key(bits(a)) - key(bits(b)))


def dec_pi():
    # Machin: pi/4 = 4 atan(1/5) - atan(1/239), Decimal at 80 digits.
    def atan_inv(n):
        x = Decimal(1) / n
        x2 = x * x
        term, total, k = x, x, 1
        while True:
            term = -term * x2
            t = term / (2 * k + 1)
            if abs(t) < Decimal(10) ** -78:
                break
            total += t
            k += 1
        return total
    return 4 * (4 * atan_inv(5) - atan_inv(239))


def dec_cos(x):
    x = Decimal(x)
    x2 = x * x
    term, total, k = Decimal(1), Decimal(1), 0
    while True:
        term = -term * x2 / ((2 * k + 1) * (2 * k + 2))
        if abs(term) < Decimal(10) ** -78:
            break
        total += term
        k += 1
    return total


def dfrac(x):
    return Decimal(Fraction(x).numerator) / Decimal(Fraction(x).denominator)


table = [
    ("MAX_COORDINATE", "1e8", 0x4197d78400000000),
    ("GEOMETRIC_EPS", "1e-6", 0x3eb0c6f7a0b5ed8d),
    ("ANGLE_EPS", "1e-9", 0x3e112e0be826d695),
    ("PARALLEL_REL_TOL", "1e-7", 0x3e7ad7f29abcaf48),
    ("MIN_LEN_SQ", "1e-12", 0x3d719799812dea11),
    ("DET_EPS", "1e-12", 0x3d719799812dea11),
    ("AREA_EPS", "1e-5", 0x3ee4f8b588e368f1),
    ("DENOM_EPS", "1e-15", 0x3cd203af9ee75616),
    ("NORMALIZATION_EPS", "1e-18", 0x3c32725dd1d243ac),
    ("UNDERFLOW_EPS", "1e-300", 0x01a56e1fc2f8f359),
    ("MIN_ARC_STEP_RAD", "0.01", 0x3f847ae147ae147b),
    ("TESSELLATION_CHORD_ERROR", "0.01", 0x3f847ae147ae147b),
    ("TEXT_WIDTH_FACTOR", "0.6", 0x3fe3333333333333),
    ("DIM_CHAIN_MERGE_DIST", "1e-3", 0x3f50624dd2f1a9fc),
    ("INV_SQRT_2_DECIMAL", "0.70710678118654752440", 0x3fe6a09e667f3bcd),
    ("MAX_SAFE_INTEGRAL", "9007199254740992", 0x4340000000000000),
    ("literal_1e-14", "1e-14", 0x3d06849b86a12b9b),
]
for name, dec, archived in table:
    ref = float(Fraction(dec))
    print(f"const {name} oracle_bits={bits(ref):x} archived_bits={archived:x} match={int(bits(ref) == archived)}")

inv = float(Fraction(Decimal(2).sqrt() / 2))
print(f"inv_sqrt2_correctly_rounded_bits={bits(inv):x} match_policy={int(bits(inv) == 0x3fe6a09e667f3bcd)}")

g = 1e-6
print(f"geps_sq_double_ulp_vs_min_len_sq={ulp_dist(g * g, 1e-12)}")
print(f"angle_abs_quotient_ulp_vs_1e-14={ulp_dist(g / 1e8, 1e-14)}")
u = math.ulp(1e8)
print(f"max_coord_in_2p26_2p27={int(2.0**26 <= 1e8 < 2.0**27)} ulp_1e8={u!r} equals_2m26={int(u == 2.0**-26)}")
print(f"geps_over_ulp_double={g / u!r} exact_stored={float(Fraction(g) / Fraction(u))!r}")
print(f"geps_over_parallel_rel_tol={g / 1e-7!r}")
dmin = sys.float_info.min
print(f"underflow_over_dbl_min={1e-300 / dmin!r} is_normal={int(1e-300 >= dmin)}")
pi = dec_pi()
deg = dfrac(1e-9) * 180 / pi
print(f"angle_eps_deg={deg:.12e}")
print(f"max_plus_eps_minus_max={(1e8 + 1e-6) - 1e8!r}")
print(f"ulp_over_denom_eps={u / 1e-15!r}")

step = dfrac(0.01)
one_minus_cos = 1 - dec_cos(step / 2)
print(f"sagitta_R1e8_exact_step={Decimal(10) ** 8 * one_minus_cos:.9f} m")
print(f"clamp_radius={dfrac(0.01) / one_minus_cos:.9f} m")
q = (math.pi / 2) / 0.01
print(f"quarter_steps_double={q!r} ceil={math.ceil(q)}")
real_step = (pi / 2) / 158
print(f"quarter_realised_sagitta_R1e8={Decimal(10) ** 8 * (1 - dec_cos(real_step / 2)):.9f} m")
print(f"quarter_realised_sagitta_R801={Decimal(801) * (1 - dec_cos(real_step / 2)):.12f} m")
print(f"quarter_realised_sagitta_R1000={Decimal(1000) * (1 - dec_cos(real_step / 2)):.12f} m")

h = Fraction(2.0 * 1e-6)
P = [(Fraction(0), Fraction(0)), (Fraction(1, 2), Fraction(0)), (Fraction(1, 2), h), (Fraction(1, 4), h)]
A = Fraction(0)
cx = Fraction(0)
cy = Fraction(0)
for i in range(4):
    x0, y0 = P[i]
    x1, y1 = P[(i + 1) % 4]
    cr = x0 * y1 - x1 * y0
    A += cr
    cx += (x0 + x1) * cr
    cy += (y0 + y1) * cr
A /= 2
cx /= 6 * A
cy /= 6 * A
avx = sum(p[0] for p in P) / 4
avy = sum(p[1] for p in P) / 4
print(f"trap_area_exact={float(A)!r} area_over_geps={float(A / Fraction(1e-6))!r}")
print(f"trap_cx={cx} avx={avx} dx={avx - cx} dy_over_h={(avy - cy) / h} dy={float(avy - cy)!r}")
print(f"dx_over_geps={float((avx - cx) / Fraction(1e-6))!r} area_lt_area_eps={int(A < Fraction(1e-5))}")

print(f"one_um_len_sq_eq_min={int(g * g == 1e-12)} sqrt_eq_geps={int(math.sqrt(g * g) == g)}")
print(f"size_max_to_double_is_2p64={int(float(2**64 - 1) == 2.0**64)}")
print(f"two_p54_lt_int64_max={int(2**54 < 2**63 - 1)}")
print(f"hatch_cap_bytes={32 * 1000000} mib={32 * 1000000 / 2**20!r}")
print(f"arc_angle_tol_monotone_at_max={int(g / 1e8 == 1e-14)}")
