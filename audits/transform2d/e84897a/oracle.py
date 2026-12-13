# Independent sin/cos oracle for the transform2d audit.
# Decimal Machin pi plus a Taylor series. Not libm and not nscad math.
# Reads trig lines from the kernel driver:
#   trig <name> <angle_hex> <sin_hex> <cos_hex> <px_hex> <py_hex>
# px, py are rotation(angle) applied to (1e8, 0).

import sys
from decimal import Decimal, getcontext, ROUND_HALF_EVEN, ROUND_FLOOR

getcontext().prec = 80
getcontext().rounding = ROUND_HALF_EVEN


def double_from_hex(text):
    bits = int(text, 16)
    sign = -1 if (bits >> 63) else 1
    exp = (bits >> 52) & 0x7FF
    frac = bits & ((1 << 52) - 1)
    if exp == 0x7FF:
        return None
    if exp == 0:
        if frac == 0:
            return Decimal(0)
        return Decimal(sign) * Decimal(frac) * (Decimal(2) ** Decimal(-1074))
    mant = frac + (1 << 52)
    power = exp - 1023 - 52
    return Decimal(sign) * Decimal(mant) * (Decimal(2) ** Decimal(power))


def floor_log2(x):
    # Largest integer e with 2^e <= x. x > 0.
    integer = int(x.to_integral_value(rounding=ROUND_FLOOR))
    if integer > 0:
        return integer.bit_length() - 1
    e = 0
    y = x
    while y < 1:
        y *= 2
        e -= 1
    return e


def double_bits(x):
    if x is None:
        return None
    sign = 0
    if x.is_signed():
        sign = 1
        x = -x
    if x.is_zero():
        return sign << 63
    exp = floor_log2(x)
    if exp < -1022:
        bits = int((x / (Decimal(2) ** Decimal(-1074))).to_integral_value(ROUND_HALF_EVEN))
        if bits <= 0:
            return sign << 63
        if bits >= (1 << 52):
            bits = (1 << 52) - 1
        return (sign << 63) | bits
    mant = x / (Decimal(2) ** Decimal(exp))
    unit = Decimal(2) ** Decimal(-52)
    rounded = (mant / unit).to_integral_value(ROUND_HALF_EVEN) * unit
    if rounded == 2:
        rounded = Decimal(1)
        exp += 1
    if exp > 1023:
        return None
    frac = int(((rounded - Decimal(1)) / unit).to_integral_value(ROUND_HALF_EVEN))
    return (sign << 63) | ((exp + 1023) << 52) | frac


def ulp_distance(hex_a, hex_b):
    a = int(hex_a, 16)
    b = int(hex_b, 16)

    def ordered(bits):
        if bits & (1 << 63):
            return (~bits) & ((1 << 64) - 1)
        return bits | (1 << 63)

    return abs(ordered(a) - ordered(b))


def machin_pi():
    def atan_small(z):
        z = Decimal(z)
        z2 = z * z
        term = z
        total = term
        k = 0
        while True:
            k += 1
            term *= z2
            step = term / Decimal(2 * k + 1)
            if k % 2 == 1:
                total -= step
            else:
                total += step
            if step.copy_abs() < Decimal("1e-75"):
                return total

    return Decimal(16) * atan_small(Decimal(1) / Decimal(5)) - Decimal(4) * atan_small(
        Decimal(1) / Decimal(239)
    )


PI = machin_pi()
TWO_PI = PI * 2


def reduce_mod(x):
    # y in (-pi, pi]. n = floor((x + pi) / (2*pi)).
    q = (x + PI) / TWO_PI
    n = q.to_integral_value(rounding=ROUND_FLOOR)
    y = x - n * TWO_PI
    if y > PI:
        y -= TWO_PI
    if y <= -PI:
        y += TWO_PI
    return y


def sin_cos(x):
    y = reduce_mod(x)
    y2 = y * y
    s_term = y
    c_term = Decimal(1)
    s = s_term
    c = c_term
    k = 0
    while True:
        k += 1
        s_term *= y2 / Decimal((2 * k) * (2 * k + 1))
        s += s_term if (k % 2 == 0) else -s_term
        c_term *= y2 / Decimal((2 * k - 1) * (2 * k))
        c += c_term if (k % 2 == 0) else -c_term
        if s_term.copy_abs() < Decimal("1e-70") and c_term.copy_abs() < Decimal("1e-70"):
            break
        if k > 10000:
            break
    return s, c


def hex16(bits):
    return f"0x{bits:016x}"


def main():
    # Self-check: sin(1) and cos(0), and pi against a known truncation.
    s1, c1 = sin_cos(Decimal(1))
    print(f"selfcheck sin1 {s1}")
    print(f"selfcheck cos1 {c1}")
    print(f"selfcheck pi {PI}")
    # cos of the exact mathematical pi/2 is 0. The series at the reduced 0 is exact.
    s_half, c_half = sin_cos(PI / 2)
    print(f"selfcheck sin_true_half_pi {s_half}")
    print(f"selfcheck cos_true_half_pi {c_half}")

    if len(sys.argv) < 2:
        return
    radius = Decimal("1e8")
    with open(sys.argv[1], "r", encoding="ascii") as handle:
        for raw in handle:
            parts = raw.split()
            if len(parts) != 7 or parts[0] != "trig":
                continue
            name, angle_hex, sin_hex, cos_hex, px_hex, py_hex = parts[1:]
            angle = double_from_hex(angle_hex)
            if angle is None:
                print(f"oracle {name} nonfinite_angle")
                continue
            s_ref, c_ref = sin_cos(angle)
            s_bits = double_bits(s_ref)
            c_bits = double_bits(c_ref)
            if s_bits is None or c_bits is None:
                print(f"oracle {name} ref_overflow")
                continue
            ulp_s = ulp_distance(sin_hex, hex16(s_bits))
            ulp_c = ulp_distance(cos_hex, hex16(c_bits))
            px = double_from_hex(px_hex)
            py = double_from_hex(py_hex)
            true_x = radius * c_ref
            true_y = radius * s_ref
            err_x = px - true_x
            err_y = py - true_y
            err = (err_x * err_x + err_y * err_y).sqrt()
            print(
                f"oracle {name} ulp_sin {ulp_s} ulp_cos {ulp_c} "
                f"pos_err {err} ref_sin {hex16(s_bits)} ref_cos {hex16(c_bits)}"
            )


if __name__ == "__main__":
    main()
