"""Independent correctly-rounded reference for the math audit.

Truth is a 50-digit Decimal series / identity, not nscad and not libm.
Reads a TSV written by measure_math and prints one measurement per line.
"""

import math
import struct
import sys
from decimal import Decimal, ROUND_FLOOR, ROUND_HALF_EVEN, getcontext, localcontext

PRECIS = 80
getcontext().prec = PRECIS
PI = Decimal(
    "3.14159265358979323846264338327950288419716939937510"
    "58209749445923078164062862089986280348253421170679"
)
HALF_PI = PI / 2
QUARTER_PI = PI / 4
TWO_PI = PI * 2

NAMED = {
    "0000000000000000": "+0",
    "8000000000000000": "-0",
    "3fe0000000000000": "0.5",
    "3ff0000000000000": "1",
    "3fe0c152382d7365": "fl(pi/6)",
    "3fe921fb54442d18": "fl(pi/4)",
    "3ff0c152382d7365": "fl(pi/3)",
    "3ff921fb54442d18": "fl(pi/2)",
    "400921fb54442d18": "fl(pi)",
    "401921fb54442d18": "fl(2pi)",
    "412e848000000000": "1e6",
    "4130000000000000": "2^20",
    "4059000000000000": "100",
    "7ff0000000000000": "+inf",
    "fff0000000000000": "-inf",
}


def hex_of(f):
    u = struct.unpack("<Q", struct.pack("<d", f))[0]
    return f"{u:016x}"


def from_hex(h):
    u = int(h, 16)
    return struct.unpack("<d", struct.pack("<Q", u))[0]


def signbit(f):
    return struct.unpack("<Q", struct.pack("<d", f))[0] >> 63


def _even_bits(f):
    return (struct.unpack("<Q", struct.pack("<d", f))[0] & 1) == 0


def dec_to_f64(d):
    """Round a Decimal to binary64, ties to even. float(Decimal) is not ties-to-even."""
    if d.is_nan():
        return float("nan")
    neg = d.is_signed()
    a = -d if neg else d

    def apply(f):
        if not neg:
            return f
        return -f

    if a == 0:
        return apply(0.0)
    two = Decimal(2)
    two1024 = two ** 1024
    if a >= two1024:
        return apply(float("inf"))
    f = float(a)
    if f == float("inf"):
        maxf = (two - two ** -52) * (two ** 1023)
        mid = (maxf + two1024) / 2
        if a < mid:
            return apply(float.fromhex("0x1.fffffffffffffp+1023"))
        return apply(float("inf"))
    if f == 0.0:
        minsub = two ** -1074
        if a > minsub / 2:
            return apply(float.fromhex("0x0.0000000000001p-1022"))
        return apply(0.0)
    cands = [f, math.nextafter(f, 0.0)]
    up = math.nextafter(f, float("inf"))
    if up != float("inf"):
        cands.append(up)
    best = None
    best_dist = None
    for c in cands:
        dist = abs(Decimal(c) - a)
        if best is None or dist < best_dist:
            best = c
            best_dist = dist
        elif dist == best_dist and _even_bits(c):
            best = c
    return apply(best)


def ulp_distance(a, b):
    if a != a or b != b:
        return None
    ia = struct.unpack("<q", struct.pack("<d", a))[0]
    ib = struct.unpack("<q", struct.pack("<d", b))[0]
    if (ia & 0x7FFFFFFFFFFFFFFF) == 0 and (ib & 0x7FFFFFFFFFFFFFFF) == 0:
        return 0
    if ia < 0:
        ia = -0x8000000000000000 - ia
    if ib < 0:
        ib = -0x8000000000000000 - ib
    return abs(ia - ib)


def classify(got, truth):
    """Return (ulp or None, status). status is ok, both_inf, both_nan, mismatch."""
    got_nan = got != got
    tru_nan = truth != truth
    if got_nan or tru_nan:
        if got_nan and tru_nan:
            return 0, "both_nan"
        return None, "mismatch"
    if got == 0.0 and truth == 0.0:
        if signbit(got) != signbit(truth):
            return 0, "sign_zero"
        return 0, "ok"
    got_inf = got == float("inf") or got == float("-inf")
    tru_inf = truth == float("inf") or truth == float("-inf")
    if got_inf or tru_inf:
        if got_inf and tru_inf and signbit(got) == signbit(truth):
            return 0, "both_inf"
        return None, "mismatch"
    return ulp_distance(got, truth), "ok"


def sin_cos_r(r):
    with localcontext() as ctx:
        ctx.prec = PRECIS
        ctx.rounding = ROUND_HALF_EVEN
        x2 = r * r
        s = r
        c = Decimal(1)
        ts = r
        tc = Decimal(1)
        for n in range(1, 30):
            tc = tc * (-x2) / (Decimal(2 * n - 1) * Decimal(2 * n))
            c = c + tc
            ts = ts * (-x2) / (Decimal(2 * n) * Decimal(2 * n + 1))
            s = s + ts
        return s, c


def reduce_pos(ax):
    with localcontext() as ctx:
        ctx.prec = PRECIS
        ctx.rounding = ROUND_HALF_EVEN
        q = ax / HALF_PI
        n = int((q + Decimal("0.5")).to_integral_value(ROUND_FLOOR))
        r = ax - Decimal(n) * HALF_PI
        guard = 0
        while r > QUARTER_PI and guard < 4:
            r = r - HALF_PI
            n = n + 1
            guard = guard + 1
        while r < -QUARTER_PI and guard < 8:
            r = r + HALF_PI
            n = n - 1
            guard = guard + 1
        return n, r


def sin_dec(x):
    if x == 0:
        return Decimal("-0") if x.is_signed() else Decimal(0)
    ax = -x if x < 0 else x
    n, r = reduce_pos(ax)
    s, c = sin_cos_r(r)
    q = n & 3
    if q == 0:
        y = s
    elif q == 1:
        y = c
    elif q == 2:
        y = -s
    else:
        y = -c
    return -y if x < 0 else y


def cos_dec(x):
    ax = -x if x < 0 else x
    n, r = reduce_pos(ax)
    s, c = sin_cos_r(r)
    q = n & 3
    if q == 0:
        return c
    if q == 1:
        return -s
    if q == 2:
        return -c
    return s


def tan_dec(x):
    s = sin_dec(x)
    c = cos_dec(x)
    if c == 0:
        return Decimal("Infinity") if s > 0 else Decimal("-Infinity")
    return s / c


def atan_series(a):
    # |a| <= 0.5. 120 terms leave an error far below 1e-40.
    with localcontext() as ctx:
        ctx.prec = PRECIS + 8
        ctx.rounding = ROUND_HALF_EVEN
        a2 = a * a
        term = a
        s = a
        for n in range(1, 120):
            term = term * (-a2)
            s = s + term / Decimal(2 * n + 1)
        return +s


def atan_reduced(a):
    # 0 <= a <= 1
    if a > Decimal("0.5"):
        u = (a - 1) / (a + 1)
        return QUARTER_PI + atan_series(u)
    return atan_series(a)


def atan_dec(x):
    with localcontext() as ctx:
        ctx.prec = PRECIS + 8
        ctx.rounding = ROUND_HALF_EVEN
        a = -x if x < 0 else x
        if a == 0:
            return x
        if a.is_infinite():
            y = HALF_PI
            return -y if x < 0 else y
        if a > 1:
            y = HALF_PI - atan_reduced(1 / a)
        else:
            y = atan_reduced(a)
        return -y if x < 0 else y


def atan2_dec(y, x):
    with localcontext() as ctx:
        ctx.prec = PRECIS
        ctx.rounding = ROUND_HALF_EVEN
        if y.is_nan() or x.is_nan():
            return Decimal("NaN")
        y_pos = y > 0 or (y == 0 and not str(y).startswith("-"))
        # Decimal signed zero: Decimal("-0") copies the sign.
        y_neg = y.is_signed()
        x_neg = x.is_signed()
        if y == 0 and x == 0:
            if x_neg:
                return -PI if y_neg else PI
            return y
        if x.is_infinite() and y.is_infinite():
            base = QUARTER_PI if not x_neg else (PI - QUARTER_PI)
            return -base if y_neg else base
        if x.is_infinite():
            if x_neg:
                return -PI if y_neg else PI
            return Decimal("-0") if y_neg else Decimal(0)
        if y.is_infinite():
            return -HALF_PI if y_neg else HALF_PI
        if x == 0:
            return -HALF_PI if y_neg else HALF_PI
        if x > 0:
            return atan_dec(y / x)
        if y_neg:
            return atan_dec(y / x) - PI
        return atan_dec(y / x) + PI


def asin_dec(x):
    with localcontext() as ctx:
        ctx.prec = PRECIS
        ctx.rounding = ROUND_HALF_EVEN
        if x < -1 or x > 1:
            return Decimal("NaN")
        if x == 1:
            return HALF_PI
        if x == -1:
            return -HALF_PI
        one = Decimal(1)
        return atan2_dec(x, (one - x * x).sqrt())


def acos_dec(x):
    with localcontext() as ctx:
        ctx.prec = PRECIS
        ctx.rounding = ROUND_HALF_EVEN
        if x < -1 or x > 1:
            return Decimal("NaN")
        if x == 1:
            return Decimal(0)
        if x == -1:
            return PI
        one = Decimal(1)
        return atan2_dec((one - x * x).sqrt(), x)


def hypot_dec(x, y):
    with localcontext() as ctx:
        ctx.prec = PRECIS
        ctx.rounding = ROUND_HALF_EVEN
        ax = -x if x < 0 else x
        ay = -y if y < 0 else y
        if ax.is_infinite() or ay.is_infinite():
            return Decimal("Infinity")
        if ax.is_nan() or ay.is_nan():
            return Decimal("NaN")
        return (ax * ax + ay * ay).sqrt()


def f64_of_dec(d):
    if d.is_nan():
        return float("nan")
    return dec_to_f64(d)


def self_check():
    fails = 0

    def check(name, cond):
        nonlocal fails
        if not cond:
            fails = fails + 1
            sys.stdout.write("SELFCHECK fail %s\n" % name)

    # Tie to even: midpoint 1 + 2^-53 rounds to 1.0 (even mantissa).
    mid = Decimal(1) + (Decimal(2) ** Decimal(-53))
    check("tie_even", float(mid) == 1.0)
    # Just above the tie rounds up.
    up = Decimal(1) + (Decimal(2) ** Decimal(-53)) + (Decimal(2) ** Decimal(-80))
    check("tie_above", float(up) == float.fromhex("0x1.0000000000001p+0"))
    check("sin_pi_over_2", f64_of_dec(sin_dec(HALF_PI)) == 1.0)
    check("cos_0", f64_of_dec(cos_dec(Decimal(0))) == 1.0)
    check("sin_0", f64_of_dec(sin_dec(Decimal(0))) == 0.0)
    check("sin_pi_over_6", f64_of_dec(sin_dec(PI / 6)) == 0.5)
    check("cos_pi_over_3", f64_of_dec(cos_dec(PI / 3)) == 0.5)
    root2_over_2 = (Decimal(2).sqrt()) / 2
    check(
        "cos_pi_over_4",
        hex_of(f64_of_dec(cos_dec(QUARTER_PI))) == hex_of(f64_of_dec(root2_over_2)),
    )
    check("hypot_3_4", f64_of_dec(hypot_dec(Decimal(3), Decimal(4))) == 5.0)
    check("atan_1", hex_of(f64_of_dec(atan_dec(Decimal(1)))) == "3fe921fb54442d18")
    check("asin_1", hex_of(f64_of_dec(asin_dec(Decimal(1)))) == "3ff921fb54442d18")
    check("acos_m1", hex_of(f64_of_dec(acos_dec(Decimal(-1)))) == "400921fb54442d18")
    # fl(pi/2) is below true pi/2, so cos(fl(pi/2)) is a small positive.
    fl_pio2 = Decimal(from_hex("3ff921fb54442d18"))
    c = f64_of_dec(cos_dec(fl_pio2))
    check("cos_fl_pio2_pos_tiny", c > 0.0 and c < 1e-15)
    if fails == 0:
        sys.stdout.write("SELFCHECK pass=12\n")
    else:
        sys.stdout.write("SELFCHECK fails=%d\n" % fails)
    return fails


class Stat:
    def __init__(self, name):
        self.name = name
        self.n = 0
        self.hist = [0, 0, 0]  # 0, 1, >=2 finite ulp
        self.gt1 = 0
        self.mismatch = 0
        self.sign_zero = 0
        self.max_ulp = 0
        self.max_line = ""
        self.fail_lines = []

    def add(self, ulp, status, detail):
        self.n = self.n + 1
        if status == "sign_zero":
            self.sign_zero = self.sign_zero + 1
            self.fail_lines.append("SIGNZERO %s %s" % (self.name, detail))
            return
        if status == "mismatch":
            self.mismatch = self.mismatch + 1
            self.fail_lines.append("MISMATCH %s %s" % (self.name, detail))
            return
        if ulp is None:
            self.mismatch = self.mismatch + 1
            self.fail_lines.append("MISMATCH %s %s" % (self.name, detail))
            return
        if ulp > self.max_ulp:
            self.max_ulp = ulp
            self.max_line = detail
        if ulp == 0:
            self.hist[0] = self.hist[0] + 1
        elif ulp == 1:
            self.hist[1] = self.hist[1] + 1
        else:
            self.hist[2] = self.hist[2] + 1
        if ulp > 1:
            self.gt1 = self.gt1 + 1
            if len(self.fail_lines) < 25:
                self.fail_lines.append("GT1 %s ulp=%d %s" % (self.name, ulp, detail))

    def emit(self):
        sys.stdout.write(
            "CR %s n=%d ulp0=%d ulp1=%d ulpge2=%d gt1=%d mismatch=%d sign_zero=%d max_ulp=%d\n"
            % (
                self.name,
                self.n,
                self.hist[0],
                self.hist[1],
                self.hist[2],
                self.gt1,
                self.mismatch,
                self.sign_zero,
                self.max_ulp,
            )
        )
        if self.max_line:
            sys.stdout.write("CRWORST %s ulp=%d %s\n" % (self.name, self.max_ulp, self.max_line))
        for line in self.fail_lines:
            sys.stdout.write(line + "\n")


def detail_unary(tag, x, got, truth_f, ulp):
    name = NAMED.get(hex_of(x), "")
    err = abs(Decimal(got) - Decimal(truth_f)) if (got == got and truth_f == truth_f) else Decimal("NaN")
    return "x=%s got=%s truth=%s abs=%s %s" % (
        hex_of(x),
        hex_of(got),
        hex_of(truth_f),
        format(err, ".3e"),
        name,
    )


def score(path):
    stats = {}

    def st(name):
        if name not in stats:
            stats[name] = Stat(name)
        return stats[name]

    reduce_n_bad = 0
    reduce_n = 0
    reduce_max_abs = Decimal(0)
    reduce_worst = ""
    const_notes = []

    with open(path, "r", encoding="ascii") as fh:
        for raw in fh:
            line = raw.strip()
            if not line or line.startswith("#"):
                continue
            p = line.split()
            tag = p[0]
            if tag == "SIN":
                x = from_hex(p[1])
                got = from_hex(p[2])
                truth = f64_of_dec(sin_dec(Decimal(x)))
                ulp, status = classify(got, truth)
                st("sin").add(ulp, status, detail_unary("sin", x, got, truth, ulp))
            elif tag == "COS":
                x = from_hex(p[1])
                got = from_hex(p[2])
                truth = f64_of_dec(cos_dec(Decimal(x)))
                ulp, status = classify(got, truth)
                st("cos").add(ulp, status, detail_unary("cos", x, got, truth, ulp))
            elif tag == "TAN":
                x = from_hex(p[1])
                got = from_hex(p[2])
                truth = f64_of_dec(tan_dec(Decimal(x)))
                ulp, status = classify(got, truth)
                st("tan").add(ulp, status, detail_unary("tan", x, got, truth, ulp))
            elif tag == "ASIN":
                x = from_hex(p[1])
                got = from_hex(p[2])
                truth = f64_of_dec(asin_dec(Decimal(x)))
                ulp, status = classify(got, truth)
                st("asin").add(ulp, status, detail_unary("asin", x, got, truth, ulp))
            elif tag == "ACOS":
                x = from_hex(p[1])
                got = from_hex(p[2])
                truth = f64_of_dec(acos_dec(Decimal(x)))
                ulp, status = classify(got, truth)
                st("acos").add(ulp, status, detail_unary("acos", x, got, truth, ulp))
            elif tag == "ATAN":
                x = from_hex(p[1])
                got = from_hex(p[2])
                truth = f64_of_dec(atan_dec(Decimal(x)))
                ulp, status = classify(got, truth)
                st("atan").add(ulp, status, detail_unary("atan", x, got, truth, ulp))
            elif tag == "ATAN2":
                y = from_hex(p[1])
                x = from_hex(p[2])
                got = from_hex(p[3])
                truth = f64_of_dec(atan2_dec(Decimal(y), Decimal(x)))
                ulp, status = classify(got, truth)
                det = "y=%s x=%s got=%s truth=%s" % (hex_of(y), hex_of(x), hex_of(got), hex_of(truth))
                st("atan2").add(ulp, status, det)
            elif tag == "HYPOT":
                x = from_hex(p[1])
                y = from_hex(p[2])
                got = from_hex(p[3])
                truth = f64_of_dec(hypot_dec(Decimal(x), Decimal(y)))
                ulp, status = classify(got, truth)
                det = "x=%s y=%s got=%s truth=%s" % (hex_of(x), hex_of(y), hex_of(got), hex_of(truth))
                st("hypot").add(ulp, status, det)
            elif tag == "SINDEG":
                deg = from_hex(p[1])
                got = from_hex(p[2])
                rad = Decimal(deg) * PI / Decimal(180)
                truth = f64_of_dec(sin_dec(rad))
                ulp, status = classify(got, truth)
                st("sin_deg").add(ulp, status, detail_unary("sin_deg", deg, got, truth, ulp))
            elif tag == "COSDEG":
                deg = from_hex(p[1])
                got = from_hex(p[2])
                rad = Decimal(deg) * PI / Decimal(180)
                truth = f64_of_dec(cos_dec(rad))
                ulp, status = classify(got, truth)
                st("cos_deg").add(ulp, status, detail_unary("cos_deg", deg, got, truth, ulp))
            elif tag == "KSIN":
                x = from_hex(p[1])
                got = from_hex(p[2])
                truth = f64_of_dec(sin_dec(Decimal(x)))
                ulp, status = classify(got, truth)
                st("kernel_sin").add(ulp, status, detail_unary("ksin", x, got, truth, ulp))
            elif tag == "KCOS":
                x = from_hex(p[1])
                got = from_hex(p[2])
                truth = f64_of_dec(cos_dec(Decimal(x)))
                ulp, status = classify(got, truth)
                st("kernel_cos").add(ulp, status, detail_unary("kcos", x, got, truth, ulp))
            elif tag == "SINRED":
                x = from_hex(p[1])
                got = from_hex(p[2])
                truth = f64_of_dec(sin_dec(Decimal(x)))
                ulp, status = classify(got, truth)
                st("sin_after_reduce_large").add(
                    ulp, status, detail_unary("sinred", x, got, truth, ulp)
                )
            elif tag == "COSRED":
                x = from_hex(p[1])
                got = from_hex(p[2])
                truth = f64_of_dec(cos_dec(Decimal(x)))
                ulp, status = classify(got, truth)
                st("cos_after_reduce_large").add(
                    ulp, status, detail_unary("cosred", x, got, truth, ulp)
                )
            elif tag == "REDUCE":
                x = from_hex(p[1])
                n_code = int(p[2])
                rhi = from_hex(p[3])
                rlo = from_hex(p[4])
                ax = Decimal(x)
                if ax < 0:
                    ax = -ax
                n_true, r_true = reduce_pos(ax)
                r_code = Decimal(rhi) + Decimal(rlo)
                err = abs(r_code - r_true)
                reduce_n = reduce_n + 1
                if n_code != n_true:
                    reduce_n_bad = reduce_n_bad + 1
                    if reduce_n_bad <= 10:
                        sys.stdout.write(
                            "REDUCE_N x=%s n_code=%d n_true=%d\n" % (hex_of(x), n_code, n_true)
                        )
                if err > reduce_max_abs:
                    reduce_max_abs = err
                    reduce_worst = "x=%s n=%d abs_err=%s" % (hex_of(x), n_code, format(err, ".3e"))
            elif tag == "CONST":
                const_notes.append(p)

    order = [
        "sin",
        "cos",
        "tan",
        "asin",
        "acos",
        "atan",
        "atan2",
        "hypot",
        "sin_deg",
        "cos_deg",
        "kernel_sin",
        "kernel_cos",
        "sin_after_reduce_large",
        "cos_after_reduce_large",
    ]
    for name in order:
        if name in stats:
            stats[name].emit()
    sys.stdout.write(
        "REDUCE n=%d n_mismatch=%d max_abs_rem=%s %s\n"
        % (reduce_n, reduce_n_bad, format(reduce_max_abs, ".3e"), reduce_worst)
    )
    for p in const_notes:
        if len(p) >= 3 and p[1] == "deg_to_rad":
            got = from_hex(p[2])
            truth = f64_of_dec(PI / Decimal(180))
            ulp, status = classify(got, truth)
            sys.stdout.write(
                "CONST deg_to_rad ulp=%s status=%s got=%s truth=%s\n"
                % (ulp, status, hex_of(got), hex_of(truth))
            )
        elif len(p) >= 3 and p[1] == "two_pi":
            got = from_hex(p[2])
            truth = f64_of_dec(TWO_PI)
            ulp, status = classify(got, truth)
            abs_err = abs(Decimal(got) - TWO_PI)
            sys.stdout.write(
                "CONST two_pi ulp=%s status=%s got=%s truth=%s abs=%s\n"
                % (ulp, status, hex_of(got), hex_of(truth), format(abs_err, ".3e"))
            )
        elif len(p) >= 3 and p[1] == "pi":
            got = from_hex(p[2])
            truth = f64_of_dec(PI)
            ulp, status = classify(got, truth)
            sys.stdout.write(
                "CONST pi ulp=%s status=%s got=%s truth=%s\n"
                % (ulp, status, hex_of(got), hex_of(truth))
            )


def main():
    fails = self_check()
    if fails:
        return 1
    if len(sys.argv) < 2:
        return 0
    score(sys.argv[1])
    return 0


if __name__ == "__main__":
    sys.exit(main())
