#include <bit>
#include <cstdint>
#include <cstdio>

#if defined(NSCAD_AUDIT_GUARD)
#  if defined(_MSC_VER) && !defined(__clang__)
#    pragma fp_contract(off)
#  elif defined(__clang__)
#    pragma STDC FP_CONTRACT OFF
#  endif
#endif

static double mul_add(double a, double b, double c) {
    volatile double aa = a;
    volatile double bb = b;
    volatile double cc = c;
    return aa * bb + cc;
}

int main() {
    const double a = 0x1.0000000000001p+0;
    const double b = 0x1.0000000000001p+0;
    const double c = -0x1.0000000000002p+0;
    const double y = mul_add(a, b, c);
    const std::uint64_t bits = std::bit_cast<std::uint64_t>(y);
    std::printf("CANARY bits=%016llx\n", static_cast<unsigned long long>(bits));
    return 0;
}
