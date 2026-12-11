// Independent audit driver for nscad::kernel::policy.
// References: IEEE-754 binary64 decoding, integer dyadics, and a
// Machin arctangent series. Does not call std::floor or std::ceil.
#include "nscad/policy.hpp"

#include <cfloat>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ios>
#include <limits>

namespace {

int g_overflow = 0;
constexpr int LIMBS = 176;

struct Big {
    std::uint32_t a[LIMBS]{};

    void clear() {
        for (int i = 0; i < LIMBS; ++i) a[i] = 0;
    }
    bool is_zero() const {
        for (int i = 0; i < LIMBS; ++i)
            if (a[i]) return false;
        return true;
    }
    bool is_u64(std::uint64_t v) const {
        if (a[0] != static_cast<std::uint32_t>(v)) return false;
        if (a[1] != static_cast<std::uint32_t>(v >> 32)) return false;
        for (int i = 2; i < LIMBS; ++i)
            if (a[i]) return false;
        return true;
    }
    void set_u64(std::uint64_t v) {
        clear();
        a[0] = static_cast<std::uint32_t>(v);
        a[1] = static_cast<std::uint32_t>(v >> 32);
    }
    int bitlen() const {
        for (int i = LIMBS - 1; i >= 0; --i) {
            if (!a[i]) continue;
            for (int b = 31; b >= 0; --b) {
                if ((a[i] >> b) & 1u) return i * 32 + b;
            }
        }
        return -1;
    }
    int cmp(const Big& o) const {
        for (int i = LIMBS - 1; i >= 0; --i) {
            if (a[i] < o.a[i]) return -1;
            if (a[i] > o.a[i]) return 1;
        }
        return 0;
    }
    bool shl(int k) {
        if (k < 0) {
            g_overflow = 1;
            return false;
        }
        if (k == 0) return true;
        const int top = bitlen();
        if (top >= 0 && top + k >= LIMBS * 32) {
            g_overflow = 1;
            return false;
        }
        const int limbs = k / 32;
        const int bits = k % 32;
        if (limbs) {
            for (int i = LIMBS - 1; i >= limbs; --i) a[i] = a[i - limbs];
            for (int i = 0; i < limbs; ++i) a[i] = 0;
        }
        if (bits) {
            std::uint32_t carry = 0;
            for (int i = 0; i < LIMBS; ++i) {
                const std::uint32_t next = a[i] >> (32 - bits);
                a[i] = (a[i] << bits) | carry;
                carry = next;
            }
        }
        return true;
    }
    void shr(int k) {
        if (k <= 0) return;
        const int limbs = k / 32;
        const int bits = k % 32;
        if (limbs >= LIMBS) {
            clear();
            return;
        }
        if (limbs) {
            for (int i = 0; i < LIMBS - limbs; ++i) a[i] = a[i + limbs];
            for (int i = LIMBS - limbs; i < LIMBS; ++i) a[i] = 0;
        }
        if (bits) {
            for (int i = 0; i < LIMBS - 1; ++i) {
                a[i] = (a[i] >> bits) | (a[i + 1] << (32 - bits));
            }
            a[LIMBS - 1] >>= bits;
        }
    }
    void add(const Big& o) {
        std::uint64_t c = 0;
        for (int i = 0; i < LIMBS; ++i) {
            c += static_cast<std::uint64_t>(a[i]) + o.a[i];
            a[i] = static_cast<std::uint32_t>(c);
            c >>= 32;
        }
        if (c) g_overflow = 1;
    }
    void sub(const Big& o) {
        if (cmp(o) < 0) {
            g_overflow = 1;
            return;
        }
        std::int64_t br = 0;
        for (int i = 0; i < LIMBS; ++i) {
            std::int64_t d = static_cast<std::int64_t>(a[i]) - o.a[i] - br;
            if (d < 0) {
                d += 4294967296LL;
                br = 1;
            } else {
                br = 0;
            }
            a[i] = static_cast<std::uint32_t>(d);
        }
    }
    void mul_u64(std::uint64_t m) {
        unsigned __int128 c = 0;
        for (int i = 0; i < LIMBS; ++i) {
            c += static_cast<unsigned __int128>(a[i]) * m;
            a[i] = static_cast<std::uint32_t>(c);
            c >>= 32;
        }
        if (c) g_overflow = 1;
    }
};

Big mul_big(const Big& x, const Big& y) {
    Big r;
    if (x.bitlen() >= 0 && y.bitlen() >= 0 && x.bitlen() + y.bitlen() >= LIMBS * 32) {
        g_overflow = 1;
    }
    for (int i = 0; i < LIMBS; ++i) {
        if (!x.a[i]) continue;
        unsigned __int128 c = 0;
        for (int j = 0; i + j < LIMBS; ++j) {
            c += static_cast<unsigned __int128>(r.a[i + j]) +
                 static_cast<unsigned __int128>(x.a[i]) * y.a[j];
            r.a[i + j] = static_cast<std::uint32_t>(c);
            c >>= 32;
        }
        if (c) g_overflow = 1;
    }
    return r;
}

Big pow10(int k) {
    Big r;
    r.set_u64(1);
    for (int i = 0; i < k; ++i) r.mul_u64(10);
    return r;
}

Big div_big(Big num, const Big& den) {
    Big q;
    if (den.is_zero()) {
        g_overflow = 1;
        return q;
    }
    Big rem;
    const int nb = num.bitlen();
    for (int i = nb; i >= 0; --i) {
        rem.shl(1);
        const int limb = i / 32;
        const int bit = i % 32;
        if ((num.a[limb] >> bit) & 1u) rem.a[0] |= 1u;
        if (rem.cmp(den) >= 0) {
            rem.sub(den);
            q.a[limb] |= 1u << bit;
        }
    }
    return q;
}

Big isqrt(Big n) {
    Big res;
    if (n.is_zero()) return res;
    const int hb = n.bitlen();
    const int twok = hb & ~1;
    Big bit;
    bit.a[twok / 32] = 1u << (twok % 32);
    while (!bit.is_zero()) {
        Big trial = res;
        trial.add(bit);
        if (n.cmp(trial) >= 0) {
            n.sub(trial);
            res.shr(1);
            res.add(bit);
        } else {
            res.shr(1);
        }
        bit.shr(2);
    }
    return res;
}

void mask_low(Big& x, int bits) {
    const int limb = bits / 32;
    const int bit = bits % 32;
    int i = limb;
    if (bit) {
        x.a[limb] &= (bit == 32) ? 0xffffffffu : ((1u << bit) - 1u);
        i = limb + 1;
    }
    for (; i < LIMBS; ++i) x.a[i] = 0;
}

Big atan_inv_fixed(int m, int P) {
    Big mpow;
    mpow.set_u64(static_cast<std::uint64_t>(m));
    int sign = 1;
    Big acc;
    for (int k = 0; k < 400; ++k) {
        Big num;
        num.set_u64(1);
        num.shl(P);
        Big den = mpow;
        den.mul_u64(static_cast<std::uint64_t>(2 * k + 1));
        Big term = div_big(num, den);
        if (term.is_zero()) break;
        if (sign > 0) acc.add(term);
        else acc.sub(term);
        sign = -sign;
        mpow.mul_u64(static_cast<std::uint64_t>(m));
        mpow.mul_u64(static_cast<std::uint64_t>(m));
    }
    return acc;
}

bool pi_prefix_ok(const Big& pi_fixed, int P) {
    Big ip = pi_fixed;
    ip.shr(P);
    if (!ip.is_u64(3)) return false;
    Big frac = pi_fixed;
    mask_low(frac, P);
    const char* expect = "14159265358979323846";
    for (int i = 0; i < 20; ++i) {
        frac.mul_u64(10);
        Big digit_big = frac;
        digit_big.shr(P);
        if (digit_big.bitlen() > 5) return false;
        const int digit = static_cast<int>(digit_big.a[0]);
        if (digit) {
            Big sub;
            sub.a[P / 32] = 1u << (P % 32);
            sub.mul_u64(static_cast<std::uint64_t>(digit));
            frac.sub(sub);
        }
        if (digit != expect[i] - '0') return false;
    }
    return true;
}

void format_sci(char* out, std::size_t n, int sign, Big num, const Big& den_in) {
    if (num.is_zero()) {
        std::snprintf(out, n, "0");
        return;
    }
    if (den_in.is_zero()) {
        std::snprintf(out, n, "den0");
        g_overflow = 1;
        return;
    }
    Big den = den_in;
    int exp = 0;
    if (num.cmp(den) >= 0) {
        while (true) {
            Big d10 = den;
            d10.mul_u64(10);
            if (num.cmp(d10) < 0) break;
            den = d10;
            ++exp;
            if (exp > 20000) {
                g_overflow = 1;
                break;
            }
        }
    } else {
        while (num.cmp(den) < 0) {
            num.mul_u64(10);
            --exp;
            if (exp < -20000) {
                g_overflow = 1;
                break;
            }
        }
    }
    char digs[24];
    for (int i = 0; i < 18; ++i) {
        int digit = 0;
        while (num.cmp(den) >= 0 && digit < 10) {
            num.sub(den);
            ++digit;
        }
        digs[i] = static_cast<char>('0' + digit);
        num.mul_u64(10);
    }
    digs[18] = 0;
    std::snprintf(out, n, "%c%c.%se%+d", sign < 0 ? '-' : '+', digs[0], digs + 1, exp);
}

struct Dy {
    int sgn;
    int e;
    std::uint64_t mant;
    bool zero;
    bool nonfinite;
};

Dy split_dy(double v) {
    Dy d{};
    std::uint64_t bits = 0;
    std::memcpy(&bits, &v, sizeof(bits));
    const int sign = static_cast<int>(bits >> 63);
    const int expf = static_cast<int>((bits >> 52) & 0x7ff);
    const std::uint64_t frac = bits & 0x000fffffffffffffULL;
    if (expf == 0x7ff) {
        d.nonfinite = true;
        return d;
    }
    if (expf == 0 && frac == 0) {
        d.zero = true;
        return d;
    }
    d.sgn = sign ? -1 : 1;
    if (expf == 0) {
        d.e = -1074;
        d.mant = frac;
    } else {
        d.e = expf - 1023 - 52;
        d.mant = (1ULL << 52) | frac;
    }
    return d;
}

int cmp_mag(std::uint64_t m1, int e1, std::uint64_t m2, int e2) {
    if (m1 == 0 && m2 == 0) return 0;
    if (m1 == 0) return -1;
    if (m2 == 0) return 1;
    Big b1;
    b1.set_u64(m1);
    Big b2;
    b2.set_u64(m2);
    if (e1 == e2) return b1.cmp(b2);
    if (e1 > e2) {
        b1.shl(e1 - e2);
        return b1.cmp(b2);
    }
    b2.shl(e2 - e1);
    return b1.cmp(b2);
}

// Exact |a-b| ? eps for finite a, b, eps. Returns -1, 0, +1.
int cmp_abs_diff_eps(double a, double b, double eps) {
    const Dy da = split_dy(a);
    const Dy db = split_dy(b);
    const Dy de = split_dy(eps);
    std::uint64_t dm = 0;
    int dexp = 0;
    if (da.zero && db.zero) {
        dm = 0;
        dexp = 0;
    } else if (da.zero) {
        dm = db.mant;
        dexp = db.e;
    } else if (db.zero) {
        dm = da.mant;
        dexp = da.e;
    } else if (da.sgn != db.sgn) {
        Big m1;
        m1.set_u64(da.mant);
        Big m2;
        m2.set_u64(db.mant);
        const int e = da.e < db.e ? da.e : db.e;
        if (da.e > e) m1.shl(da.e - e);
        if (db.e > e) m2.shl(db.e - e);
        m1.add(m2);
        if (de.zero) return (m1.is_zero() ? 0 : 1);
        Big em;
        em.set_u64(de.mant);
        if (e == de.e) return m1.cmp(em);
        if (e > de.e) {
            m1.shl(e - de.e);
            return m1.cmp(em);
        }
        em.shl(de.e - e);
        return m1.cmp(em);
    } else {
        const int c = cmp_mag(da.mant, da.e, db.mant, db.e);
        std::uint64_t hi_m, lo_m;
        int hi_e, lo_e;
        if (c >= 0) {
            hi_m = da.mant;
            hi_e = da.e;
            lo_m = db.mant;
            lo_e = db.e;
        } else {
            hi_m = db.mant;
            hi_e = db.e;
            lo_m = da.mant;
            lo_e = da.e;
        }
        if (c == 0) {
            dm = 0;
            dexp = 0;
        } else {
            Big hi;
            hi.set_u64(hi_m);
            Big lo;
            lo.set_u64(lo_m);
            const int e = hi_e < lo_e ? hi_e : lo_e;
            if (hi_e > e) hi.shl(hi_e - e);
            if (lo_e > e) lo.shl(lo_e - e);
            hi.sub(lo);
            if (de.zero) return hi.is_zero() ? 0 : 1;
            Big em;
            em.set_u64(de.mant);
            if (e == de.e) return hi.cmp(em);
            if (e > de.e) {
                hi.shl(e - de.e);
                return hi.cmp(em);
            }
            em.shl(de.e - e);
            return hi.cmp(em);
        }
    }
    if (dm == 0) {
        if (de.zero) return 0;
        if (eps < 0.0) return 1;
        return -1;
    }
    if (de.zero) return 1;
    return cmp_mag(dm, dexp, de.mant, de.e);
}

bool exact_le(double a, double b, double eps) {
    if (eps < 0.0) return false;
    return cmp_abs_diff_eps(a, b, eps) <= 0;
}

struct FloorRef {
    bool finite;
    bool in_safe;
    bool beyond_pos;
    bool beyond_neg;
    std::int64_t value;
};

FloorRef ieee_floor(double v) {
    FloorRef r{};
    std::uint64_t bits = 0;
    std::memcpy(&bits, &v, sizeof(bits));
    const int sign = static_cast<int>(bits >> 63);
    const int expf = static_cast<int>((bits >> 52) & 0x7ff);
    const std::uint64_t frac = bits & 0x000fffffffffffffULL;
    if (expf == 0x7ff) return r;
    r.finite = true;
    if (expf == 0) {
        r.in_safe = true;
        r.value = (sign && frac) ? -1 : 0;
        return r;
    }
    const int E = expf - 1023;
    const std::uint64_t mant = (1ULL << 52) | frac;
    if (E < 0) {
        r.in_safe = true;
        r.value = sign ? -1 : 0;
        return r;
    }
    if (E >= 52) {
        if (E == 52) {
            r.in_safe = true;
            r.value = sign ? -static_cast<std::int64_t>(mant) : static_cast<std::int64_t>(mant);
            return r;
        }
        if (E == 53 && frac == 0) {
            r.in_safe = true;
            r.value = sign ? -9007199254740992LL : 9007199254740992LL;
            return r;
        }
        if (sign) r.beyond_neg = true;
        else r.beyond_pos = true;
        return r;
    }
    const int shift = 52 - E;
    const std::uint64_t ip = mant >> shift;
    const std::uint64_t fp = mant & ((1ULL << shift) - 1ULL);
    r.in_safe = true;
    if (!sign) r.value = static_cast<std::int64_t>(ip);
    else if (fp) r.value = -static_cast<std::int64_t>(ip + 1);
    else r.value = -static_cast<std::int64_t>(ip);
    return r;
}

FloorRef ieee_ceil(double v) {
    FloorRef f = ieee_floor(-v);
    FloorRef c{};
    if (!f.finite) return c;
    c.finite = true;
    if (f.beyond_pos) {
        c.beyond_neg = true;
        return c;
    }
    if (f.beyond_neg) {
        c.beyond_pos = true;
        return c;
    }
    c.in_safe = true;
    c.value = -f.value;
    return c;
}

void signed_err_cr(double v, const Big& N, const Big& D, char* err, int* cr) {
    const Dy a = split_dy(v);
    if (a.nonfinite) {
        std::snprintf(err, 64, "nonfinite");
        *cr = 0;
        return;
    }
    Big left;
    Big right;
    Big den;
    if (a.zero) {
        std::snprintf(err, 64, "0");
        if (N.is_zero()) {
            *cr = 1;
            return;
        }
        format_sci(err, 64, -1, N, D);
        *cr = 0;
        return;
    }
    if (a.e >= 0) {
        left.set_u64(a.mant);
        left.shl(a.e);
        Big scaled = mul_big(left, D);
        left = scaled;
        right = N;
        den = D;
    } else {
        left = D;
        left.mul_u64(a.mant);
        right = N;
        right.shl(-a.e);
        den = D;
        den.shl(-a.e);
    }
    int sign = 0;
    Big num;
    if (a.sgn > 0) {
        const int c = left.cmp(right);
        if (c == 0) {
            std::snprintf(err, 64, "0");
            *cr = 1;
            return;
        }
        if (c > 0) {
            sign = 1;
            num = left;
            num.sub(right);
        } else {
            sign = -1;
            num = right;
            num.sub(left);
        }
    } else {
        sign = -1;
        num = left;
        num.add(right);
    }
    format_sci(err, 64, sign, num, den);
    int cmp = 0;
    if (a.e - 1 >= 0) {
        Big rhs = den;
        rhs.shl(a.e - 1);
        cmp = num.cmp(rhs);
    } else {
        Big lhs = num;
        lhs.shl(1 - a.e);
        cmp = lhs.cmp(den);
    }
    if (cmp < 0) *cr = 1;
    else if (cmp > 0) *cr = 0;
    else *cr = ((a.mant & 1ULL) == 0) ? 1 : 0;
}

using nscad::kernel::policy::checked_ceil_to_int64;
using nscad::kernel::policy::checked_ceil_to_size;
using nscad::kernel::policy::checked_floor_to_int64;
using nscad::kernel::policy::checked_floor_to_size;
using nscad::kernel::policy::checked_stream_size;
using nscad::kernel::policy::is_zero;
using nscad::kernel::policy::nearly_equal;

const std::uint64_t kSentinel = 0x5A5A5A5A5A5A5A5AULL;

void report_const(const char* name, double stored, const Big& N, const Big& D, const char* literal) {
    char err[64];
    int cr = 0;
    signed_err_cr(stored, N, D, err, &cr);
    const double parsed = std::strtod(literal, nullptr);
    std::printf("CONST %s hex=%a signed_err=%s cr=%d strtod=%d\n", name, stored, err, cr,
                stored == parsed ? 1 : 0);
}

}  // namespace

int main() {
    using namespace nscad::kernel::policy;
    std::printf("ENV bits=%d size_max=%llu ldbl_mant=%d streamoff_bytes=%d llong_bytes=%d\n",
                static_cast<int>(sizeof(void*) * 8), static_cast<unsigned long long>(SIZE_MAX),
                static_cast<int>(LDBL_MANT_DIG), static_cast<int>(sizeof(std::streamoff)),
                static_cast<int>(sizeof(long long)));

    const int pow_ok = pow10(6).is_u64(1000000) ? 1 : 0;
    Big n2;
    n2.set_u64(2);
    const int is2 = isqrt(n2).is_u64(1) ? 1 : 0;
    Big n100;
    n100.set_u64(100);
    const int is100 = isqrt(n100).is_u64(10) ? 1 : 0;
    Big n2801;
    n2801.set_u64(1);
    n2801.shl(801);
    Big root = isqrt(n2801);
    Big root2 = mul_big(root, root);
    Big gap = n2801;
    gap.sub(root2);
    Big two_root = root;
    two_root.mul_u64(2);
    const int is2801 = (root2.cmp(n2801) <= 0 && gap.cmp(two_root) <= 0 && g_overflow == 0) ? 1 : 0;

    constexpr int P = 256;
    Big a5 = atan_inv_fixed(5, P);
    Big a239 = atan_inv_fixed(239, P);
    a5.mul_u64(16);
    a239.mul_u64(4);
    a5.sub(a239);
    const int pi_ok = pi_prefix_ok(a5, P) ? 1 : 0;

    Big one;
    one.set_u64(1);
    char err_one[64];
    int cr_one = 0;
    signed_err_cr(1.0, one, one, err_one, &cr_one);
    Big ten;
    ten.set_u64(10);
    char err_tenth[64];
    int cr_tenth = 0;
    signed_err_cr(0.1, one, ten, err_tenth, &cr_tenth);

    const double half_down = std::nextafter(0.5, 0.0);
    const int exact_le_ok =
        (exact_le(1.5, 1.0, 0.5) && !exact_le(1.5, 1.0, half_down) && !exact_le(1.0, 1.0, -1.0) &&
         exact_le(1.0, 1.0, -0.0) && exact_le(0.0, GEOMETRIC_EPS, GEOMETRIC_EPS))
            ? 1
            : 0;

    int floor_ref_mismatch = 0;
    auto expect_floor = [&](double v, std::int64_t want) {
        const FloorRef f = ieee_floor(v);
        if (!f.finite || !f.in_safe || f.value != want) ++floor_ref_mismatch;
    };
    auto expect_ceil = [&](double v, std::int64_t want) {
        const FloorRef f = ieee_ceil(v);
        if (!f.finite || !f.in_safe || f.value != want) ++floor_ref_mismatch;
    };
    auto expect_beyond = [&](double v, bool pos) {
        const FloorRef f = ieee_floor(v);
        if (!f.finite || f.in_safe || (pos ? !f.beyond_pos : !f.beyond_neg)) ++floor_ref_mismatch;
    };
    expect_floor(0.0, 0);
    expect_floor(-0.0, 0);
    expect_floor(0x1.4p1, 2);
    expect_ceil(0x1.4p1, 3);
    expect_floor(-0x1.4p1, -3);
    expect_ceil(-0x1.4p1, -2);
    expect_floor(0.5, 0);
    expect_ceil(0.5, 1);
    expect_floor(-0.5, -1);
    expect_ceil(-0.5, 0);
    expect_floor(0x1p53, 9007199254740992LL);
    expect_ceil(0x1p53, 9007199254740992LL);
    expect_floor(-0x1p53, -9007199254740992LL);
    expect_ceil(-0x1p53, -9007199254740992LL);
    expect_floor(0x1p53 - 1.0, 9007199254740991LL);
    expect_ceil(0x1p53 - 1.0, 9007199254740991LL);
    expect_beyond(0x1p53 + 2.0, true);
    expect_beyond(-(0x1p53 + 2.0), false);
    expect_floor(0x1p52 - 0.5, 4503599627370495LL);
    expect_ceil(0x1p52 - 0.5, 4503599627370496LL);
    expect_floor(0x1p51 + 0.5, 2251799813685248LL);
    expect_ceil(0x1p51 + 0.5, 2251799813685249LL);
    expect_floor(std::numeric_limits<double>::denorm_min(), 0);
    expect_ceil(std::numeric_limits<double>::denorm_min(), 1);
    expect_floor(-std::numeric_limits<double>::denorm_min(), -1);
    expect_ceil(-std::numeric_limits<double>::denorm_min(), 0);
    expect_floor(std::numeric_limits<double>::min(), 0);
    expect_ceil(std::numeric_limits<double>::min(), 1);

    std::printf(
        "REF pow10_6=%d isqrt2=%d isqrt100=%d isqrt2801=%d pi_ok=%d err_one=%s cr_one=%d "
        "err_tenth=%s cr_tenth=%d exact_le=%d floor_ref_mismatch=%d overflow=%d\n",
        pow_ok, is2, is100, is2801, pi_ok, err_one, cr_one, err_tenth, cr_tenth, exact_le_ok,
        floor_ref_mismatch, g_overflow);
    if (!pow_ok || !is2 || !is100 || !is2801 || !pi_ok || cr_one != 1 || cr_tenth != 1 ||
        !exact_le_ok || floor_ref_mismatch || g_overflow) {
        return 1;
    }

    const int below_ok = std::nextafter(0x1p53, 0.0) == (0x1p53 - 1.0);
    const int above_ok = std::nextafter(0x1p53, 1e300) == (0x1p53 + 2.0);
    std::printf("EDGE binade_2p53 below_eq_m1=%d above_eq_p2=%d\n", below_ok ? 1 : 0, above_ok ? 1 : 0);

    report_const("MAX_COORDINATE", MAX_COORDINATE, [&] {
        Big n;
        n.set_u64(100000000ULL);
        return n;
    }(), one, "1e8");
    report_const("GEOMETRIC_EPS", GEOMETRIC_EPS, one, pow10(6), "1e-6");
    report_const("ANGLE_EPS", ANGLE_EPS, one, pow10(9), "1e-9");
    report_const("PARALLEL_REL_TOL", PARALLEL_REL_TOL, one, pow10(7), "1e-7");
    report_const("MIN_LEN_SQ", MIN_LEN_SQ, one, pow10(12), "1e-12");
    report_const("DET_EPS", DET_EPS, one, pow10(12), "1e-12");
    report_const("AREA_EPS", AREA_EPS, one, pow10(5), "1e-5");
    report_const("DENOM_EPS", DENOM_EPS, one, pow10(15), "1e-15");
    report_const("NORMALIZATION_EPS", NORMALIZATION_EPS, one, pow10(18), "1e-18");
    report_const("UNDERFLOW_EPS", UNDERFLOW_EPS, one, pow10(300), "1e-300");
    report_const("MIN_ARC_STEP_RAD", MIN_ARC_STEP_RAD, one, pow10(2), "0.01");
    report_const("TESSELLATION_CHORD_ERROR", TESSELLATION_CHORD_ERROR, one, pow10(2), "0.01");
    Big three;
    three.set_u64(3);
    Big five;
    five.set_u64(5);
    report_const("TEXT_WIDTH_FACTOR", TEXT_WIDTH_FACTOR, three, five, "0.6");
    report_const("DIM_CHAIN_MERGE_DIST", DIM_CHAIN_MERGE_DIST, one, pow10(3), "1e-3");
    report_const("ANGLE_ABS", ANGLE_ABS, one, pow10(14), "1e-14");
    Big two53;
    two53.set_u64(1);
    two53.shl(53);
    report_const("MAX_SAFE_INTEGRAL", MAX_SAFE_INTEGRAL, two53, one, "9007199254740992");
    report_const("INV_SQRT_2", INV_SQRT_2, root, [&] {
        Big d;
        d.set_u64(1);
        d.shl(401);
        return d;
    }(), "0.70710678118654752440");

    const double angle_div = GEOMETRIC_EPS / MAX_COORDINATE;
    std::printf("REL angle_abs_eq_div=%d min_arc_eq_chord=%d\n", angle_div == ANGLE_ABS ? 1 : 0,
                MIN_ARC_STEP_RAD == TESSELLATION_CHORD_ERROR ? 1 : 0);

    const Dy gdy = split_dy(GEOMETRIC_EPS);
    Big gmant;
    gmant.set_u64(gdy.mant);
    gmant.mul_u64(gdy.mant);
    const Dy mdy = split_dy(MIN_LEN_SQ);
    const int sq_cmp = cmp_mag(gdy.mant * gdy.mant > 0 ? 0 : 0, 0, 0, 0);
    (void)sq_cmp;
    Big mm;
    mm.set_u64(mdy.mant);
    int exact_sq_cmp = 0;
    {
        Big left = gmant;
        const int e2 = gdy.e * 2;
        if (e2 == mdy.e) exact_sq_cmp = left.cmp(mm);
        else if (e2 > mdy.e) {
            left.shl(e2 - mdy.e);
            exact_sq_cmp = left.cmp(mm);
        } else {
            mm.shl(mdy.e - e2);
            exact_sq_cmp = left.cmp(mm);
        }
    }
    const double prod = GEOMETRIC_EPS * GEOMETRIC_EPS;
    std::uint64_t bits_eps = 0;
    std::memcpy(&bits_eps, &GEOMETRIC_EPS, sizeof(bits_eps));
    std::uint64_t lo = 0;
    std::uint64_t hi = bits_eps;
    {
        double one_d = 1.0;
        std::memcpy(&hi, &one_d, sizeof(hi));
    }
    while (lo + 1 < hi) {
        const std::uint64_t mid = lo + (hi - lo) / 2;
        double L = 0;
        std::memcpy(&L, &mid, sizeof(L));
        if (L * L <= MIN_LEN_SQ) lo = mid;
        else hi = mid;
    }
    double Lstar = 0;
    std::memcpy(&Lstar, &lo, sizeof(Lstar));
    const std::int64_t gap_bits =
        static_cast<std::int64_t>(bits_eps) - static_cast<std::int64_t>(lo);
    std::printf(
        "REL exact_square_vs_MIN_LEN_SQ cmp=%d double_prod_eq=%d double_prod=%a Lstar=%a "
        "eps=%a bit_gap_eps_minus_Lstar=%lld\n",
        exact_sq_cmp, prod == MIN_LEN_SQ ? 1 : 0, prod, Lstar, GEOMETRIC_EPS,
        static_cast<long long>(gap_bits));

    const double ulp = std::nextafter(MAX_COORDINATE, std::numeric_limits<double>::infinity()) -
                       MAX_COORDINATE;
    std::printf("REL ulp_max=%a eq_2neg26=%d\n", ulp, ulp == 0x1p-26 ? 1 : 0);
    {
        const Dy ud = split_dy(ulp);
        char ratio[64];
        Big num;
        num.set_u64(gdy.mant);
        Big den;
        den.set_u64(ud.mant);
        int e_num = gdy.e;
        int e_den = ud.e;
        if (e_num >= e_den) {
            num.shl(e_num - e_den);
        } else {
            den.shl(e_den - e_num);
        }
        format_sci(ratio, sizeof(ratio), 1, num, den);
        std::printf("REL geom_over_ulp=%s\n", ratio);
        const Dy dd = split_dy(DENOM_EPS);
        Big n2b;
        n2b.set_u64(dd.mant);
        Big d2b;
        d2b.set_u64(ud.mant);
        if (dd.e >= ud.e) n2b.shl(dd.e - ud.e);
        else d2b.shl(ud.e - dd.e);
        format_sci(ratio, sizeof(ratio), 1, n2b, d2b);
        std::printf("REL denom_over_ulp=%s\n", ratio);
    }

    const double dbl_min = std::numeric_limits<double>::min();
    const double sqrt_min = 0x1p-511;
    char u_over[64];
    char s_over[64];
    {
        const Dy uu = split_dy(UNDERFLOW_EPS);
        const Dy dm = split_dy(dbl_min);
        Big n;
        n.set_u64(uu.mant);
        Big d;
        d.set_u64(dm.mant);
        if (uu.e >= dm.e) n.shl(uu.e - dm.e);
        else d.shl(dm.e - uu.e);
        format_sci(u_over, sizeof(u_over), 1, n, d);
        const Dy sm = split_dy(sqrt_min);
        Big n3;
        n3.set_u64(sm.mant);
        Big d3;
        d3.set_u64(uu.mant);
        if (sm.e >= uu.e) n3.shl(sm.e - uu.e);
        else d3.shl(uu.e - sm.e);
        format_sci(s_over, sizeof(s_over), 1, n3, d3);
    }
    std::printf(
        "REL underflow_gt_dblmin=%d underflow_over_dblmin=%s sqrt_dblmin_eq_2neg511=%d "
        "sqrt_dblmin_over_underflow=%s\n",
        UNDERFLOW_EPS > dbl_min ? 1 : 0, u_over, sqrt_min == std::sqrt(dbl_min) ? 1 : 0, s_over);

    {
        const Dy ang = split_dy(ANGLE_EPS);
        Big ang_fixed;
        ang_fixed.set_u64(ang.mant);
        if (ang.e + P >= 0) ang_fixed.shl(ang.e + P);
        Big num = ang_fixed;
        num.mul_u64(180);
        char deg[64];
        format_sci(deg, sizeof(deg), 1, num, a5);
        Big comment_num = a5;
        comment_num.mul_u64(57);
        Big comment_den = ang_fixed;
        comment_den.mul_u64(180);
        comment_den.mul_u64(1000000);
        char ratio[64];
        format_sci(ratio, sizeof(ratio), 1, comment_num, comment_den);
        std::printf("REL angle_eps_degrees=%s comment_over_true=%s\n", deg, ratio);
    }

    const bool size_is_safe = static_cast<double>(static_cast<std::uint64_t>(MAX_SIZE_FROM_DOUBLE)) ==
                              MAX_SAFE_INTEGRAL;
    std::printf(
        "REL max_safe_eq_2p53=%d entity_plus1_eq_safe=%d size_bound_eq_safe=%d "
        "constraints_eq_entities=%d undo_bytes=%llu doc_bytes=%llu json_values=%llu "
        "max_entity_id=%llu\n",
        MAX_SAFE_INTEGRAL == 0x1p53 ? 1 : 0,
        (MAX_ENTITY_ID + 1ULL) == static_cast<std::uint64_t>(MAX_SAFE_INTEGRAL) ? 1 : 0,
        MAX_SIZE_FROM_DOUBLE == MAX_SAFE_INTEGRAL ? 1 : 0, MAX_CONSTRAINTS == MAX_ENTITIES ? 1 : 0,
        static_cast<unsigned long long>(MAX_UNDO_BYTES),
        static_cast<unsigned long long>(MAX_DOCUMENT_BYTES),
        static_cast<unsigned long long>(MAX_JSON_VALUES),
        static_cast<unsigned long long>(MAX_ENTITY_ID));
    (void)size_is_safe;
    std::printf(
        "INT hatch_scanlines=%lld hatch_segments=%llu hatch_edge_tests=%llu snap_pairs=%llu "
        "entities=%llu simple_vertices=%llu json_depth=%llu semantic=%llu,%llu,%llu,%llu,%llu "
        "dim_precision=%u\n",
        static_cast<long long>(MAX_HATCH_SCANLINES_PER_PATTERN_LINE),
        static_cast<unsigned long long>(MAX_HATCH_SEGMENTS),
        static_cast<unsigned long long>(MAX_HATCH_EDGE_TESTS),
        static_cast<unsigned long long>(MAX_SNAP_PAIR_TESTS),
        static_cast<unsigned long long>(MAX_ENTITIES),
        static_cast<unsigned long long>(MAX_SIMPLE_CHECK_VERTICES),
        static_cast<unsigned long long>(MAX_JSON_DEPTH),
        static_cast<unsigned long long>(MAX_SEMANTIC_KEY_BYTES),
        static_cast<unsigned long long>(MAX_SEMANTIC_TEXT_BYTES),
        static_cast<unsigned long long>(MAX_SEMANTIC_LIST_ITEMS),
        static_cast<unsigned long long>(MAX_SEMANTIC_FIELDS),
        static_cast<unsigned long long>(MAX_SEMANTIC_BYTES),
        static_cast<unsigned>(MAX_DIM_PRECISION));
    std::printf("INT formulas undo=%d doc=%d json=%d entity=%d\n",
                MAX_UNDO_BYTES == (std::size_t{256} * 1024u * 1024u) ? 1 : 0,
                MAX_DOCUMENT_BYTES == (256ull * 1024ull * 1024ull) ? 1 : 0,
                MAX_JSON_VALUES == (std::size_t{4} * 1024u * 1024u) ? 1 : 0,
                MAX_ENTITY_ID == ((std::uint64_t{1} << 53) - 1ULL) ? 1 : 0);

    auto show_near = [](const char* name, double a, double b, double eps, int use_default) {
        const bool got = use_default ? nearly_equal(a, b) : nearly_equal(a, b, eps);
        const bool finite = std::isfinite(a) && std::isfinite(b) && (use_default || std::isfinite(eps));
        if (!finite) {
            std::printf("NEAR %s got=%d exact=na ieee_eq=%d\n", name, got ? 1 : 0, (a == b) ? 1 : 0);
            return;
        }
        const double e = use_default ? GEOMETRIC_EPS : eps;
        const int cmp = (e < 0.0) ? 1 : cmp_abs_diff_eps(a, b, e);
        const int ex = (e < 0.0) ? 0 : (cmp <= 0 ? 1 : 0);
        std::printf("NEAR %s got=%d exact=%d\n", name, got ? 1 : 0, ex);
    };
    show_near("eps_boundary", 0.0, GEOMETRIC_EPS, 0.0, 1);
    show_near("one_ulp_past_eps", 0.0, std::nextafter(GEOMETRIC_EPS, 2.0), 0.0, 1);
    show_near("max_next", MAX_COORDINATE, std::nextafter(MAX_COORDINATE, 1e300), 0.0, 1);
    show_near("max_minus_1", MAX_COORDINATE, MAX_COORDINATE - 1.0, 0.0, 1);
    show_near("max_minus_eps", MAX_COORDINATE, MAX_COORDINATE - GEOMETRIC_EPS, 0.0, 1);
    show_near("equal_neg_eps", 1.0, 1.0, -1.0, 0);
    show_near("equal_neg0_eps", 1.0, 1.0, -0.0, 0);
    show_near("equal_nan_eps", 1.0, 1.0, std::numeric_limits<double>::quiet_NaN(), 0);
    show_near("nan_nan", std::numeric_limits<double>::quiet_NaN(),
              std::numeric_limits<double>::quiet_NaN(), 0.0, 1);
    show_near("posinf_posinf", std::numeric_limits<double>::infinity(),
              std::numeric_limits<double>::infinity(), 0.0, 1);
    show_near("neginf_neginf", -std::numeric_limits<double>::infinity(),
              -std::numeric_limits<double>::infinity(), 0.0, 1);
    show_near("posinf_0_infinf", std::numeric_limits<double>::infinity(), 0.0,
              std::numeric_limits<double>::infinity(), 0);
    show_near("neg0_pos0", -0.0, 0.0, 0.0, 1);
    show_near("area_tie", 1.0, 1.0 + AREA_EPS, AREA_EPS, 0);
    show_near("exact_half", 1.0, 1.5, 0.5, 0);
    show_near("just_under_half", 1.0, 1.5, half_down, 0);

    const double near_vals[] = {0.0,
                                -0.0,
                                1.0,
                                -1.0,
                                0.5,
                                -0.5,
                                GEOMETRIC_EPS,
                                std::nextafter(GEOMETRIC_EPS, 2.0),
                                MAX_COORDINATE,
                                std::nextafter(MAX_COORDINATE, 1e300),
                                MAX_COORDINATE - 1.0,
                                0x1p53,
                                -0x1p53,
                                std::numeric_limits<double>::denorm_min(),
                                -std::numeric_limits<double>::denorm_min(),
                                std::numeric_limits<double>::min(),
                                UNDERFLOW_EPS,
                                AREA_EPS,
                                1.5,
                                -1.5};
    const double near_eps[] = {GEOMETRIC_EPS, 0.0, -0.0, 0.5, -1.0, AREA_EPS, ANGLE_EPS};
    int near_n = 0;
    int near_bad = 0;
    for (double a : near_vals) {
        for (double b : near_vals) {
            for (double e : near_eps) {
                if (!std::isfinite(a) || !std::isfinite(b) || !std::isfinite(e)) continue;
                const bool got = nearly_equal(a, b, e);
                const bool ex = exact_le(a, b, e);
                const bool rounded = std::abs(a - b) <= e;
                ++near_n;
                if (got != ex) {
                    ++near_bad;
                    std::printf("NEAR_MIS a=%a b=%a eps=%a got=%d exact=%d rounded=%d\n", a, b, e,
                                got ? 1 : 0, ex ? 1 : 0, rounded ? 1 : 0);
                }
            }
        }
    }
    std::printf("SWEEP near_finite n=%d mismatch=%d\n", near_n, near_bad);

    int iso_n = 0;
    int iso_bad = 0;
    int pair_n = 0;
    int pair_bad = 0;
    auto consider = [&](double v, double e) {
        if (!std::isfinite(v) || !std::isfinite(e)) return;
        const bool z = is_zero(v, e);
        const bool ex = exact_le(v, 0.0, e);
        ++iso_n;
        if (z != ex) ++iso_bad;
        const bool nreq = nearly_equal(v, 0.0, e);
        ++pair_n;
        if (z != nreq) ++pair_bad;
    };
    const std::uint64_t fracs[] = {0ULL, 1ULL, 0x8000000000000ULL, 0xfffffffffffffULL};
    for (int expf = 0; expf <= 2047; ++expf) {
        for (std::uint64_t frac : fracs) {
            for (int sign = 0; sign <= 1; ++sign) {
                std::uint64_t bits = (static_cast<std::uint64_t>(sign) << 63) |
                                     (static_cast<std::uint64_t>(expf) << 52) | frac;
                double v = 0;
                std::memcpy(&v, &bits, sizeof(v));
                consider(v, GEOMETRIC_EPS);
                consider(v, 0.0);
                consider(v, -0.0);
                consider(v, -1.0);
            }
        }
    }
    std::printf("SWEEP iszero_exact n=%d mismatch=%d\n", iso_n, iso_bad);
    std::printf("SWEEP iszero_vs_near n=%d mismatch=%d\n", pair_n, pair_bad);
    std::printf("EDGE is_zero_eps got=%d is_zero_next got=%d is_zero_neg0 got=%d is_zero_nan got=%d "
                "is_zero_posinf got=%d is_zero_posinf_infinf got=%d\n",
                is_zero(GEOMETRIC_EPS) ? 1 : 0,
                is_zero(std::nextafter(GEOMETRIC_EPS, 2.0)) ? 1 : 0, is_zero(-0.0) ? 1 : 0,
                is_zero(std::numeric_limits<double>::quiet_NaN()) ? 1 : 0,
                is_zero(std::numeric_limits<double>::infinity()) ? 1 : 0,
                is_zero(std::numeric_limits<double>::infinity(),
                        std::numeric_limits<double>::infinity())
                    ? 1
                    : 0);

    const std::uint64_t bound64 = static_cast<std::uint64_t>(MAX_SIZE_FROM_DOUBLE);
    int n_floor = 0, bad_floor = 0, n_ceil = 0, bad_ceil = 0;
    int n_fs = 0, bad_fs = 0, n_cs = 0, bad_cs_math = 0, bad_cs_contract = 0;
    int math_outside = 0;
    auto check_conv = [&](double v) {
        const FloorRef fl = ieee_floor(v);
        const FloorRef ce = ieee_ceil(v);
        std::int64_t out_i = static_cast<std::int64_t>(kSentinel);
        const bool okf = checked_floor_to_int64(v, out_i);
        ++n_floor;
        if (!fl.finite || !fl.in_safe) {
            if (okf || static_cast<std::uint64_t>(out_i) != kSentinel) ++bad_floor;
        } else if (!okf || out_i != fl.value) {
            ++bad_floor;
        }
        out_i = static_cast<std::int64_t>(kSentinel);
        const bool okc = checked_ceil_to_int64(v, out_i);
        ++n_ceil;
        if (!ce.finite || !ce.in_safe) {
            if (okc || static_cast<std::uint64_t>(out_i) != kSentinel) ++bad_ceil;
        } else if (!okc || out_i != ce.value) {
            ++bad_ceil;
        }
        auto size_math = [&](const FloorRef& r) {
            return r.finite && r.in_safe && r.value >= 0 &&
                   static_cast<std::uint64_t>(r.value) <= bound64;
        };
        std::size_t sz = static_cast<std::size_t>(kSentinel);
        const bool oksf = checked_floor_to_size(v, sz);
        ++n_fs;
        if (!size_math(fl)) {
            if (oksf || static_cast<std::uint64_t>(sz) != kSentinel) ++bad_fs;
        } else if (!oksf || static_cast<std::uint64_t>(sz) != static_cast<std::uint64_t>(fl.value)) {
            ++bad_fs;
        }
        sz = static_cast<std::size_t>(kSentinel);
        const bool oksc = checked_ceil_to_size(v, sz);
        ++n_cs;
        const bool math_ok = size_math(ce);
        const bool contract_ok = math_ok && !(v < 0.0);
        if (math_ok) {
            if (!oksc || static_cast<std::uint64_t>(sz) != static_cast<std::uint64_t>(ce.value))
                ++bad_cs_math;
        } else if (oksc || static_cast<std::uint64_t>(sz) != kSentinel) {
            ++bad_cs_math;
        }
        if (contract_ok) {
            if (!oksc || static_cast<std::uint64_t>(sz) != static_cast<std::uint64_t>(ce.value))
                ++bad_cs_contract;
        } else if (oksc || static_cast<std::uint64_t>(sz) != kSentinel) {
            ++bad_cs_contract;
        }
        if (math_ok != oksc && !(v < 0.0 && v > -1.0)) ++math_outside;
    };
    for (int expf = 0; expf <= 2047; ++expf) {
        for (std::uint64_t frac : fracs) {
            for (int sign = 0; sign <= 1; ++sign) {
                std::uint64_t bits = (static_cast<std::uint64_t>(sign) << 63) |
                                     (static_cast<std::uint64_t>(expf) << 52) | frac;
                double v = 0;
                std::memcpy(&v, &bits, sizeof(v));
                check_conv(v);
            }
        }
    }
    const double extra[] = {0x1.4p1, -0x1.4p1, 0.5, -0.5, 0x1p52 - 0.5, 0x1p51 + 0.5,
                            1e300, -1e300, MAX_COORDINATE, -MAX_COORDINATE, 5e9, 4294967295.0,
                            4294967296.0};
    for (double v : extra) check_conv(v);
    std::printf("SWEEP floor_i64 n=%d mismatch=%d\n", n_floor, bad_floor);
    std::printf("SWEEP ceil_i64 n=%d mismatch=%d\n", n_ceil, bad_ceil);
    std::printf("SWEEP floor_size n=%d mismatch=%d\n", n_fs, bad_fs);
    std::printf("SWEEP ceil_size_math n=%d mismatch=%d outside_open_unit=%d\n", n_cs, bad_cs_math,
                math_outside);
    std::printf("SWEEP ceil_size_contract n=%d mismatch=%d\n", n_cs, bad_cs_contract);

    auto edge_i64 = [](const char* name, double v, bool want_ok, std::int64_t want) {
        std::int64_t out = static_cast<std::int64_t>(kSentinel);
        const bool ok = checked_floor_to_int64(v, out);
        const int preserved = static_cast<std::uint64_t>(out) == kSentinel ? 1 : 0;
        if (want_ok) {
            std::printf("EDGE %s ok=%d out=%lld\n", name, ok ? 1 : 0, static_cast<long long>(out));
        } else {
            std::printf("EDGE %s ok=%d preserved=%d\n", name, ok ? 1 : 0, preserved);
        }
        (void)want;
    };
    edge_i64("floor_neg0", -0.0, true, 0);
    edge_i64("floor_2p53", 0x1p53, true, 9007199254740992LL);
    edge_i64("floor_m2p53", -0x1p53, true, -9007199254740992LL);
    edge_i64("floor_2p53_plus2", 0x1p53 + 2.0, false, 0);
    edge_i64("floor_2p60", 0x1p60, false, 0);
    edge_i64("floor_m2p63", -0x1p63, false, 0);
    edge_i64("floor_nan", std::numeric_limits<double>::quiet_NaN(), false, 0);
    edge_i64("floor_posinf", std::numeric_limits<double>::infinity(), false, 0);
    edge_i64("floor_neginf", -std::numeric_limits<double>::infinity(), false, 0);
    edge_i64("floor_1e300", 1e300, false, 0);
    {
        std::int64_t out = 0;
        const bool ok = checked_ceil_to_int64(-0.5, out);
        std::printf("EDGE ceil_i64_m0p5 ok=%d out=%lld\n", ok ? 1 : 0, static_cast<long long>(out));
    }
    {
        std::size_t sz = static_cast<std::size_t>(kSentinel);
        const bool ok = checked_ceil_to_size(-0.5, sz);
        std::printf("EDGE ceil_size_m0p5 ok=%d preserved=%d math_ceil=0\n", ok ? 1 : 0,
                    static_cast<std::uint64_t>(sz) == kSentinel ? 1 : 0);
    }
    {
        std::size_t sz = static_cast<std::size_t>(kSentinel);
        const bool ok = checked_ceil_to_size(-std::numeric_limits<double>::denorm_min(), sz);
        std::printf("EDGE ceil_size_neg_subnorm ok=%d preserved=%d\n", ok ? 1 : 0,
                    static_cast<std::uint64_t>(sz) == kSentinel ? 1 : 0);
    }
    {
        std::size_t sz = 7;
        const bool ok = checked_floor_to_size(-0.0, sz);
        std::printf("EDGE floor_size_neg0 ok=%d out=%llu\n", ok ? 1 : 0,
                    static_cast<unsigned long long>(sz));
    }
    {
        std::size_t sz = 7;
        const bool ok = checked_ceil_to_size(std::numeric_limits<double>::denorm_min(), sz);
        std::printf("EDGE ceil_size_pos_subnorm ok=%d out=%llu\n", ok ? 1 : 0,
                    static_cast<unsigned long long>(sz));
    }
    {
        std::size_t sz = 7;
        const bool okf = checked_floor_to_size(MAX_SIZE_FROM_DOUBLE, sz);
        const auto outf = static_cast<unsigned long long>(sz);
        const bool okc = checked_ceil_to_size(MAX_SIZE_FROM_DOUBLE, sz);
        std::printf("EDGE size_bound floor_ok=%d floor_out=%llu ceil_ok=%d ceil_out=%llu\n",
                    okf ? 1 : 0, outf, okc ? 1 : 0, static_cast<unsigned long long>(sz));
    }

    auto stream_case = [](const char* name, long long size, std::uint64_t maxb, int want_ok,
                          unsigned long long want) {
        std::size_t out = static_cast<std::size_t>(kSentinel);
        const bool ok = checked_stream_size(size, maxb, out);
        const int preserved = static_cast<std::uint64_t>(out) == kSentinel ? 1 : 0;
        if (want_ok) {
            std::printf("STREAM %s ok=%d out=%llu\n", name, ok ? 1 : 0,
                        static_cast<unsigned long long>(out));
            (void)want;
        } else {
            std::printf("STREAM %s ok=%d preserved=%d\n", name, ok ? 1 : 0, preserved);
            (void)want;
        }
    };
    stream_case("neg1", -1, MAX_DOCUMENT_BYTES, 0, 0);
    stream_case("llong_min", std::numeric_limits<long long>::min(), MAX_DOCUMENT_BYTES, 0, 0);
    stream_case("zero", 0, MAX_DOCUMENT_BYTES, 1, 0);
    stream_case("zero_max0", 0, 0, 1, 0);
    stream_case("one_max0", 1, 0, 0, 0);
    stream_case("at_limit", static_cast<long long>(MAX_DOCUMENT_BYTES), MAX_DOCUMENT_BYTES, 1,
                MAX_DOCUMENT_BYTES);
    stream_case("over_limit", static_cast<long long>(MAX_DOCUMENT_BYTES) + 1, MAX_DOCUMENT_BYTES, 0,
                0);
    stream_case("llong_max_unlimited", std::numeric_limits<long long>::max(),
                std::numeric_limits<std::uint64_t>::max(), 1,
                static_cast<unsigned long long>(std::numeric_limits<long long>::max()));
    stream_case("two32_unlimited", 4294967296LL, std::numeric_limits<std::uint64_t>::max(), 1,
                4294967296ULL);

    std::printf("END overflow=%d\n", g_overflow);
    return g_overflow ? 1 : 0;
}
