# Blind Web Research Report - Unit: math (pure 2D geometric CAD kernel)

Access date for every source in this report: 2026-12-12.
Research mode: blind. The local repository, its code, its wiki pages, its audit archives and its action lists were not read.
Report path: /tmp/nscad-audit/math/research.md

## 0. Method, Scope and Transcription Rules

Scope of the unit under research, as given in the task prompt (names only):

- Functions: sin, cos, sincos, sin_deg, cos_deg, sincos_deg, tan, asin, acos, atan, atan2, hypot.
- Concepts: deterministic elementary math functions, <= 1 ULP accuracy, large-angle reduction (Cody-Waite vs Payne-Hanek / modular reduction), cross-platform floating-point determinism (x86_64 vs ARM64, FMA / FP_CONTRACT, libm divergence), IEEE-754 special values (NaN, +-Inf, +-0, subnormals), overflow and underflow, domain boundary handling, degree-based exact quadrant reduction.

Method:

- Web retrieval of official documentation and of permissive-licensed source text (Sun fdlibm license; MIT-licensed musl and Julia base; Boost Software License 1.0 material was not needed).
- For copyleft software (OpenSCAD, FreeCAD, KiCad, CGAL, glibc manual) only official user or API documentation was used. No GPL, LGPL or AGPL source code was downloaded, cloned or read.
- Every statement about another system below carries a source URL, a verbatim quote and the access date.
- This report records what other systems do. It contains no recommendations, no advice and no evaluation of the audited unit.

ASCII transcription rules for verbatim quotes (the file is pure ASCII; wording is otherwise unchanged):

- plus-minus sign is written as +-
- Greek pi is written as pi
- infinity sign is written as inf
- less-than-or-equal sign is written as <=
- check mark is written as [check]
- en dash and minus sign are written as -
- square root sign is written as sqrt
- degree sign is written as deg-sign
- markdown inline-code markers and markdown emphasis markers inside quotes are omitted
- line breaks inside a quote are shown as single spaces; leading source-code comment continuation markers (the C comment star and the Julia comment hash) are removed
- LaTeX math markup in the CUDA documentation is rendered as plain ASCII (for example the plus-minus macro as +-, the infinity macro as inf, the pi macro as pi)
- table rows are rendered as name | value using the published cell order
- an elision inside a quote is marked with ... and nothing else is removed

Precedent classes used in the section headings:

- Class A: 2D CAD systems and geometric kernels.
- Class B: language and library standards.
- Class C: math libraries and deterministic-math projects.
- Class D: general-purpose libraries and language runtimes, used only where no Class A, B or C precedent was found; each such use is marked.

## 1. Class B - Published contracts for sin, cos, tan, asin, acos, atan, atan2, hypot

### 1.1 sin

Source: https://en.cppreference.com/w/c/numeric/math/sin (accessed 2026-12-12)

Quote: "If a domain error occurs, an implementation-defined value is returned (NaN where supported)."

Quote: "If a range error occurs due to underflow, the correct result (after rounding) is returned."

Quote: "if the argument is +-0, it is returned unmodified;"

Quote: "if the argument is +-inf, NaN is returned and FE_INVALID is raised;"

Quote: "if the argument is NaN, NaN is returned."

Quote: "The case where the argument is infinite is not specified to be a domain error in C, but it is defined as a domain error in POSIX."

Source: https://pubs.opengroup.org/onlinepubs/9699919799/functions/sin.html (accessed 2026-12-12)

Quote: "If x is NaN, a NaN shall be returned."

Quote: "If x is +-Inf, a domain error shall occur, and a NaN shall be returned."

Quote: "Domain Error ... The x argument is +-Inf."

Quote: "If the integer expression (math_errhandling & MATH_ERRNO) is non-zero, then errno shall be set to [EDOM]. If the integer expression (math_errhandling & MATH_ERREXCEPT) is non-zero, then the invalid floating-point exception shall be raised."

Quote: "Range Error ... The value of x is subnormal"

Quote: "If x is subnormal, a range error may occur"

### 1.2 cos

Source: https://en.cppreference.com/w/c/numeric/math/cos (accessed 2026-12-12)

Quote: "If a domain error occurs, an implementation-defined value is returned (NaN where supported)."

Quote: "if the argument is +-0, the result is 1.0 ;"

Quote: "if the argument is +-inf, NaN is returned and FE_INVALID is raised;"

Quote: "if the argument is NaN, NaN is returned."

Quote: "The case where the argument is infinite is not specified to be a domain error in C, but it is defined as a domain error in POSIX."

### 1.3 tan

Source: https://en.cppreference.com/w/c/numeric/math/tan (accessed 2026-12-12)

Quote: "If a domain error occurs, an implementation-defined value is returned (NaN where supported)."

Quote: "if the argument is +-0, it is returned unmodified;"

Quote: "if the argument is +-inf, NaN is returned and FE_INVALID is raised;"

Quote: "if the argument is NaN, NaN is returned."

Quote: "The case where the argument is infinite is not specified to be a domain error in C, but it is defined as a domain error in POSIX."

### 1.4 asin

Source: https://en.cppreference.com/w/c/numeric/math/asin (accessed 2026-12-12)

Quote: "If no errors occur, the arc sine of arg ( arcsin(arg) ) in the range [- pi 2 ; + pi 2 ] , is returned."

Quote: "Domain error occurs if arg is outside the range [-1.0; 1.0] ."

Quote: "if the argument is +-0, it is returned unmodified;"

Quote: "if |arg| > 1 , a domain error occurs and NaN is returned;"

Quote: "if the argument is NaN, NaN is returned."

### 1.5 acos

Source: https://en.cppreference.com/w/c/numeric/math/acos (accessed 2026-12-12)

Quote: "If the argument is +1, the value +0 is returned;"

Quote: "If |arg| > 1, a domain error occurs and NaN is returned;"

Quote: "if the argument is NaN, NaN is returned."

### 1.6 atan

Source: https://en.cppreference.com/w/c/numeric/math/atan (accessed 2026-12-12)

Quote: "if the argument is +-0, it is returned unmodified;"

Quote: "if the argument is +inf, +pi/2 is returned;"

Quote: "if the argument is -inf, -pi/2 is returned;"

Quote: "if the argument is NaN, NaN is returned."

Quote: "POSIX specifies that in case of underflow, arg is returned unmodified, and if that is not supported, an implementation-defined value no greater than DBL_MIN, FLT_MIN, and LDBL_MIN is returned."

### 1.7 atan2 - full special-value table

Source: https://en.cppreference.com/w/c/numeric/math/atan2 (accessed 2026-12-12)

Quote: "Computes the arc tangent of y / x using the signs of arguments to determine the correct quadrant."

Quote: "Domain error may occur if x and y are both zero."

Quote: "If x and y are both zero, domain error does not occur;"

Quote: "If x and y are both zero, range error does not occur either;"

Quote: "If y is zero, pole error does not occur;"

Quote: "If y is +-0 and x is negative or -0, +-pi is returned;"

Quote: "If y is +-0 and x is positive or +0, +-0 is returned;"

Quote: "If y is +-inf and x is finite, +-pi/2 is returned;"

Quote: "If y is +-inf and x is -inf, +-3pi/4 is returned;"

Quote: "If y is +-inf and x is +inf, +-pi/4 is returned;"

Quote: "If x is +-0 and y is negative, -pi/2 is returned;"

Quote: "If x is +-0 and y is positive, +pi/2 is returned;"

Quote: "If x is -inf and y is finite and positive, +pi is returned;"

Quote: "If x is -inf and y is finite and negative, -pi is returned;"

Quote: "If x is +inf and y is finite and positive, +0 is returned;"

Quote: "If x is +inf and y is finite and negative, -0 is returned;"

Quote: "If either x is NaN or y is NaN, NaN is returned."

Quote: "atan2(y, x) is equivalent to carg(x + I*y)."

Quote: "POSIX specifies that in case of underflow, y / x is the value returned, and if that is not supported, an implementation-defined value no greater than DBL_MIN, FLT_MIN, and LDBL_MIN is returned."

Source: https://pubs.opengroup.org/onlinepubs/9699919799/functions/atan2.html (accessed 2026-12-12)

Quote: "If either x or y is NaN, a NaN shall be returned."

Quote: "If both arguments are 0, a domain error shall not occur."

Quote: "If the correct value would cause underflow, a range error may occur, and atan(), atan2f(), and atan2l() shall return an implementation-defined value no greater in magnitude than DBL_MIN, FLT_MIN, and LDBL_MIN, respectively."

Quote: "Range Error ... The result underflows."

Quote: "An application wishing to check for error situations should set errno to zero and call feclearexcept(FE_ALL_EXCEPT) before calling these functions. On return, if errno is non-zero or fetestexcept(FE_INVALID | FE_DIVBYZERO | FE_OVERFLOW | FE_UNDERFLOW) is non-zero, an error has occurred."

### 1.8 hypot

Source: https://en.cppreference.com/w/c/numeric/math/hypot (accessed 2026-12-12)

Quote: "Computes the square root of the sum of the squares of x and y , without undue overflow or underflow at intermediate stages of the computation."

Quote: "If a range error due to overflow occurs, +HUGE_VAL , +HUGE_VALF , or +HUGE_VALL is returned."

Quote: "If a range error due to underflow occurs, the correct result (after rounding) is returned."

Quote: "hypot ( x , y ) , hypot ( y , x ) , and hypot ( x , - y ) are equivalent"

Quote: "if one of the arguments is +-0, hypot is equivalent to fabs called with the non-zero argument"

Quote: "if one of the arguments is +-inf, hypot returns +inf even if the other argument is NaN"

Quote: "otherwise, if any of the arguments is NaN, NaN is returned."

Quote: "Implementations usually guarantee precision of less than 1 ulp ( units in the last place ): GNU , BSD ."

Quote: "POSIX specifies that underflow may only occur when both arguments are subnormal and the correct result is also subnormal (this forbids naive implementations)."

Quote: "hypot ( INFINITY , NAN ) returns +inf, but sqrt ( INFINITY * INFINITY + NAN * NAN ) returns NaN."

## 2. Accuracy contracts: <= 1 ULP versus correctly rounded (<= 0.5 ULP)

### 2.1 glibc - stated accuracy goals

Source: https://sourceware.org/glibc/manual/latest/html_node/Errors-in-Math-Functions.html (accessed 2026-12-12)

Quote: "Errors are measured in "units of the last place". This is a measure for the relative error."

Quote: "Ideally the error for all functions is always less than 0.5ulps in round-to-nearest mode."

Quote: "Except for certain functions such as sqrt, fma and rint whose results are fully specified by reference to corresponding IEEE 754 floating-point operations, and conversions between strings and floating point, the GNU C Library does not aim for correctly rounded results for functions in the math library, and does not aim for correctness in whether "inexact" exceptions are raised."

Quote: "Each function with a floating-point result behaves as if it computes an infinite-precision result that is within a few ulp (in both real and complex parts, for functions with complex results) of the mathematically correct value of the function (interpreted together with ISO C or POSIX semantics for the function in question) at the exact value passed as the input."

Quote: "Functions behave as if the infinite-precision result computed is zero, infinity or NaN if and only if that is the mathematically correct infinite-precision result. They behave as if the infinite-precision result computed always has the same sign as the mathematically correct result."

Quote: "If the mathematical result is more than a few ulp above the overflow threshold for the current rounding direction, the value returned is the appropriate overflow value for the current rounding direction, with the overflow exception raised."

Quote: "If the mathematical result has magnitude well below half the least subnormal magnitude, the returned value is either zero or the least subnormal (in each case, with the correct sign), according to the current rounding direction and with the underflow exception raised."

Quote: "The GNU C Library does not aim for functions to satisfy other properties of the underlying mathematical function, such as monotonicity, where not implied by the above goals."

Quote: "Therefore many of the functions in the math library have errors. The math testsuite only flags results larger than 9ulp (or 16 for IBM long double format) as errors; although most of the implementations show errors smaller than the limit."

Quote: "A more comprehensive analysis of the GNU C Library math functions precision could be found in 'Accuracy of Mathematical Functions in Single, Double, Double Extended, and Quadruple Precision'; Brian Gladman, Vincenzo Innocente, John Mather, and Paul Zimmermann ... It does not cover complex functions, nor jn/yn, and it is only for x86_64, and for rounding to nearest, and does not cover any architecture variations."

### 2.2 fdlibm - stated accuracy target and a measured tan outlier

Source: https://www.netlib.org/fdlibm/readme (accessed 2026-12-12)

Quote: "FDLIBM (Freely Distributable LIBM) is a C math library for machines that support IEEE 754 floating-point arithmetic. In this release, only double precision is supported."

Quote: "FDLIBM is intended to provide a reasonably portable (see assumptions below), reference quality (below one ulp for major functions like sin,cos,exp,log) math library (libm.a)."

Quote: "k_tan.c error was > 1 ulp target for FDLIBM 5.2: Worst error at least 1.45 ulp at tan(1.7765241907548024E+269) = 1.7733884462610958E+16"

Quote: "5.3: Worst error 0.96 ulp"

Quote: "All exception cases in the FDLIBM functions will be mapped to one of the following four exceptions: +-huge*huge, +-tiny*tiny, +-1.0/0.0, +-0.0/0.0 (overflow) (underflow) (divided-by-zero) (invalid)"

Quote: "The default FDLIBM functions (compiled with -D_IEEE_LIBM flag) are in "IEEE spirit" (i.e., return the most reasonable result in floating-point arithmetic). If one wants FDLIBM to comply with standards like SVID, X/OPEN, or POSIX/ANSI, then one can create a multi-standard compliant FDLIBM."

### 2.3 musl - tan accuracy statement and reduction dispatch

Source: https://git.musl-libc.org/cgit/musl/plain/src/math/tan.c (accessed 2026-12-12)

Quote: "kernel function: __tan ... tangent function on [-pi/4,pi/4] __rem_pio2 ... argument reduction routine"

Quote: "Let S,C and T denote the sin, cos and tan respectively on [-PI/4, +PI/4]. Reduce the argument x to y1+y2 = x-k*pi/2 in [-pi/4 , +pi/4], and let n = k mod 4."

Quote: "Special cases: Let trig be any of sin, cos, or tan. trig(+-INF) is NaN, with signals; trig(NaN) is that NaN;"

Quote: "Accuracy: TRIG(x) returns trig(x) nearly rounded"

### 2.4 LLVM-libc - per-format accuracy table

Source: https://libc.llvm.org/headers/math/index.html (accessed 2026-12-12)

Quote (table column headers): "Family | float | double | f80 | double-double | _Float16 | _Float128 | bfloat16 | C23 Section | POSIX Docs"

Quote (legend): "[check] indicates correctly rounded for all four rounding modes; ULP values list the largest recorded error; N/A marks variants not defined for that format."

Quote (row): "sin | [check]Implemented | [check]Implemented | -Not Implemented | -Not Implemented | [check]Implemented | -Not Implemented | [check]Implemented"

Quote (row): "tan | [check]Implemented | [check]Implemented | -Not Implemented | -Not Implemented | [check]Implemented | -Not Implemented | [check]Implemented"

Quote (row): "hypot | [check]Implemented | [check]Implemented | -Not Implemented | -Not Implemented | [check]Implemented | -Not Implemented | [check]Implemented"

Quote (row): "atan | [check]Implemented | 1 ULP | -Not Implemented | -Not Implemented | [check]Implemented | -Not Implemented | [check]Implemented"

Quote (row): "atan2 | [check]Implemented | 1 ULP | -Not Implemented | -Not Implemented | [check]Implemented | 1 ULP | -Not Implemented"

Quote (row): "acos | [check]Implemented | [check]Implemented | -Not Implemented | -Not Implemented | [check]Implemented | -Not Implemented | [check]Implemented"

### 2.5 Java - 1 ulp contract and bit-for-bit reproducibility split

Source: https://docs.oracle.com/javase/8/docs/api/java/lang/Math.html (accessed 2026-12-12)

Quote: "Unlike some of the numeric methods of class StrictMath, all implementations of the equivalent functions of class Math are not defined to return the bit-for-bit same results. This relaxation permits better-performing implementations where strict reproducibility is not required."

Quote: "By default many of the Math methods simply call the equivalent method in StrictMath for their implementation. Code generators are encouraged to use platform-specific native libraries or microprocessor instructions, where available, to provide higher-performance implementations of Math methods."

Quote: "The quality of implementation specifications concern two properties: accuracy of the returned result and monotonicity of the method. Accuracy of the floating-point Math methods is measured in terms of ulps, units in the last place."

Quote: "If a method always has an error less than 0.5 ulps, the method always returns the floating-point number nearest the exact result"

Quote (sin): "If the argument is NaN or an infinity, then the result is NaN."

Quote (sin): "If the argument is zero, then the result is a zero with the same sign as the argument."

Quote (sin): "The computed result must be within 1 ulp of the exact result. Results must be semi-monotonic."

Quote (cos): "The computed result must be within 1 ulp of the exact result. Results must be semi-monotonic."

Quote (hypot): "Returns sqrt(x 2+ y 2) without intermediate overflow or underflow."

Quote (hypot): "If either argument is infinite, then the result is positive infinity."

Quote (hypot): "If either argument is NaN and neither argument is infinite, then the result is NaN."

Quote (hypot): "The computed result must be within 1 ulp of the exact result. If one parameter is held constant, the results must be semi-monotonic in the other parameter."

Quote (atan2): "If either argument is NaN, then the result is NaN."

Quote (atan2): "If the first argument is positive zero and the second argument is positive, or the first argument is positive and finite and the second argument is positive infinity, then the result is positive zero."

Source: https://docs.oracle.com/javase/8/docs/api/java/lang/StrictMath.html (accessed 2026-12-12)

Quote: "To help ensure portability of Java programs, the definitions of some of the numeric functions in this package require that they produce the same results as certain published algorithms. These algorithms are available from the well-known network library netlib as the package "Freely Distributable Math Library," fdlibm."

Quote: "The Java math library is defined with respect to fdlibm version 5.3. Where fdlibm provides more than one definition for a function (such as acos), use the "IEEE 754 core function" version (residing in a file whose name begins with the letter e). The methods which require fdlibm semantics are sin, cos, tan, asin, acos, atan, exp, log, log10, cbrt, atan2, pow, sinh, cosh, tanh, hypot, expm1, and log1p."

Quote (asin): "If the argument is NaN or its absolute value is greater than 1, then the result is NaN."

Quote (acos): "If the argument is NaN or its absolute value is greater than 1, then the result is NaN."

### 2.6 OpenCL - published ULP bounds for the function set

Source: https://registry.khronos.org/OpenCL/specs/3.0-unified/html/OpenCL_C.html (accessed 2026-12-12)

Quote: "The following table describes the minimum accuracy of single precision floating-point arithmetic operations given as ULP values. The reference value used to compute the ULP value of an arithmetic operation is the infinitely precise result."

Quote: "0 ulp is used for math functions that do not require rounding."

Quote: "Result overflow within the specified ULP error is permitted. Math functions are allowed to return infinity for a finite reference value when the next floating-point number that would be representable after the finite maximum, if there was sufficient range, meets ULP error tolerance."

Quote (table rows): "acos | <= 4 ulp", "asin | <= 4 ulp", "atan | <= 5 ulp", "atan2 | <= 6 ulp", "cos | <= 4 ulp", "sin | <= 4 ulp", "sincos | <= 4 ulp for sine and cosine values", "tan | <= 5 ulp", "hypot | <= 4 ulp", "cospi | <= 4 ulp", "sinpi | <= 4 ulp", "tanpi | <= 6 ulp", "degrees | <= 2 ulp", "radians | <= 2 ulp"

Quote: "Moreover, ulp(NaN) is NaN."

### 2.7 CORE-MATH - correct rounding project

Source: https://core-math.gitlabpages.inria.fr/ (accessed 2026-12-12)

Quote: "CORE-MATH Mission: provide on-the-shelf high performance open-source mathematical functions with correct rounding that can be integrated into current mathematical libraries (GNU libc, Intel Math Library, AMD Libm, Newlib, OpenLibm, Musl, Apple Libm, llvm-libc, Microsoft libm, CUDA libm, ROCm)"

Quote: "Available CORE-MATH functions (under MIT license):"

Quote: "correct rounding is claimed for all IEEE-754 rounding modes. For univariate binary32 functions it is checked by exhaustive search. For bivariate functions or larger formats it is checked only with respect to known hard-to-round cases."

Quote: "nine binary64 functions are integrated into the GNU libc up from release 2.44 (acosh, asinh, atanh, cosh, erf, erfc, lgamma, tanh, tgamma), and the following binary32 functions are integrated into the GNU libc up from release 2.42: acosf, acoshf, asinf, asinhf, atanf, atanhf, cbrtf, coshf, erff, erfcf, expm1f, lgammaf, log10f, log1pf, sinhf, tanf, tanhf, tgammaf, acospif, asinpif, atanpif, cospif, exp10m1f, exp2m1f, log10p1f, log2p1f, sinpif, tanpif, atan2f, atan2pif."

### 2.8 CUDA - special values published per function, accuracy delegated to an appendix

Source: https://docs.nvidia.com/cuda/archive/12.4.1/cuda-math-api/group__CUDA__MATH__SINGLE.html (accessed 2026-12-12)

Quote (atan2f): "atan2f( +- 0 , -0) returns +- pi ."

Quote (atan2f): "atan2f( +- 0 , +0) returns +- 0 ."

Quote (atan2f): "atan2f( +- 0 , x) returns +- pi for x< 0."

Quote (atan2f): "atan2f( +- 0 , x) returns +- 0 for x> 0."

Quote (atan2f): "atan2f(y, +- 0 ) returns - pi /2 for y< 0."

Quote (atan2f): "atan2f(y, +- 0 ) returns pi /2 for y> 0."

Quote (atan2f): "atan2f( +- y , - inf ) returns +- pi for finite y> 0."

Quote (atan2f): "atan2f( +- y , + inf ) returns +- 0 for finite y> 0."

Quote (atan2f): "atan2f( +- inf , x) returns +- pi /2 for finite x."

Quote (cospif): "cospif( +- 0 ) returns 1."

Quote (cospif): "cospif( +- inf ) returns NaN."

Quote (repeated for the listed functions): "For accuracy information see the CUDA C++ Programming Guide, Mathematical Functions Appendix, Single-Precision Floating-Point Functions section."

## 3. Large-angle reduction

### 3.1 fdlibm - three-word pi/2 constants and a 2/pi table

Source: https://www.netlib.org/fdlibm/e_rem_pio2.c (accessed 2026-12-12)

Quote: "__ieee754_rem_pio2(x,y) return the remainder of x rem pi/2 in y[0]+y[1] use __kernel_rem_pio2()"

Quote: "Table of constants for 2/pi, 396 Hex digits (476 decimal) of 2/pi"

Quote: "invpio2:  53 bits of 2/pi pio2_1:   first  33 bit of pi/2 pio2_1t:  pi/2 - pio2_1 pio2_2:   second 33 bit of pi/2 pio2_2t:  pi/2 - (pio2_1+pio2_2) pio2_3:   third  33 bit of pi/2 pio2_3t:  pi/2 - (pio2_1+pio2_2+pio2_3)"

Quote (constant values): "invpio2 =  6.36619772367581382433e-01", "pio2_1  =  1.57079632673412561417e+00", "pio2_1t =  6.07710050650619224932e-11", "pio2_2  =  6.07710050630396597660e-11", "pio2_2t =  2.02226624879595063154e-21", "pio2_3  =  2.02226624871116645580e-21", "pio2_3t =  8.47842766036889956997e-32"

### 3.2 fdlibm - reduction kernel whose operation count does not depend on the exponent

Source: https://www.netlib.org/fdlibm/k_rem_pio2.c (accessed 2026-12-12)

Quote: "__kernel_rem_pio2 return the last three digits of N with y = x - N*pi/2 so that |y| < pi/2."

Quote: "The method is to compute the integer (mod 8) and fraction parts of (2/pi)*x without doing the full multiplication. In general we skip the part of the product that are known to be a huge integer ( more accurately, = 0 mod 8 ). Thus the number of operations are independent of the exponent of the input."

Quote: "(2/pi) is represented by an array of 24-bit integers in ipio2[]."

Quote: "x[] The input value (must be positive) is broken into nx pieces of 24-bit integers in double precision format."

Quote: "y[] ouput result in an array of double precision numbers. The dimension of y[] is: 24-bit  precision 1 53-bit  precision 2 64-bit  precision 2 113-bit precision 3"

### 3.3 musl - reduction with evaluation-method-dependent epsilon and a large-argument path

Source: https://git.musl-libc.org/cgit/musl/plain/src/math/__rem_pio2.c (accessed 2026-12-12)

Quote: "__rem_pio2(x,y) return the remainder of x rem pi/2 in y[0]+y[1] use __rem_pio2_large() for large x"

Quote: "#if FLT_EVAL_METHOD==0 || FLT_EVAL_METHOD==1 #define EPS DBL_EPSILON #elif FLT_EVAL_METHOD==2 #define EPS LDBL_EPSILON #endif"

Quote: "caller must handle the case when reduction is not needed: |x| ~<= pi/4"

Quote: "if (ix <= 0x400f6a7a) {  /* |x| ~<= 5pi/4 */ if ((ix & 0xfffff) == 0x921fb)  /* |x| ~= pi/2 or 2pi/2 */ goto medium;  /* cancellation -- use medium case */"

Quote: "if (ix <= 0x4002d97c) {  /* |x| ~<= 3pi/4 */ if (!sign) { z = x - pio2_1;  /* one round good to 85 bits */ y[0] = z - pio2_1t; y[1] = (z-y[0]) - pio2_1t; return 1;"

### 3.4 Julia - pi-scaled and degree-scaled functions for large arguments

Source: https://raw.githubusercontent.com/JuliaLang/julia/master/base/special/trig.jl (accessed 2026-12-12)

Quote: "Compute tan(pi x) more accurately than tan(pi*x), especially for large x."

Quote: "sinpi(x::Integer) = x >= 0 ? zero(float(x)) : -zero(float(x)) cospi(x::Integer) = isodd(x) ? -one(float(x)) : one(float(x)) tanpi(x::Integer) = x >= 0 ? (isodd(x) ? -zero(float(x)) : zero(float(x))) : (isodd(x) ? zero(float(x)) : -zero(float(x)))"

Quote: "Float16, Float32 and Float64 sin/cos/sincos/tan, the corresponding functions of pi*x (sinpi, ...) and of x in degrees (sind, ...), based on CORE-MATH's sinf/cosf (https://core-math.gitlabpages.inria.fr/, MIT licensed). The angle is reduced to pi/16*(n + z) with |z| <= 1/2, and the angle-addition formulas are applied with sin(pi n/16) and cos(pi n/16) from a 32-entry table, so there is no branch on the quadrant. Float16 is computed in Float32 and Float32 in Float64, so each result is rounded only once at the end; Float64 uses hi + lo table entries and fma-based error terms instead. Only the reduction differs between radians, pi*x and degrees."

Source: https://docs.julialang.org/en/v1/base/math/ (accessed 2026-12-12)

Quote: "Compute sine of x, where x is in radians. Throw a DomainError if isinf(x), return a T(NaN) if isnan(x)."

Quote: "without any intermediate rounding. This internally uses a high precision approximation of 2pi, and so will give a more accurate result than rem(x,2pi,r)"

## 4. Degree-based trigonometry and exact quadrant handling

### 4.1 Julia - sind / cosd / tand / sincosd

Source: https://raw.githubusercontent.com/JuliaLang/julia/master/base/special/trig.jl (accessed 2026-12-12)

Quote (sind implementation): "function sind(x::Real) if isinf(x) return throw_finite_domainerror(:sind, x) elseif isnan(x) return x end rx = copysign(float(rem(x,360)),x) rx isa IEEEFloat && return sind(rx) arx = abs(rx) if rx == zero(rx) return rx elseif arx < oftype(rx,45) return sin(deg2rad(rx)) elseif arx <= oftype(rx,135) y = deg2rad(oftype(rx,90) - arx) return copysign(cos(y),rx) elseif arx == oftype(rx,180) return copysign(zero(rx),rx) elseif arx < oftype(rx,225) y = deg2rad((oftype(rx,180) - arx)*sign(rx)) return sin(y) elseif arx <= oftype(rx,315) y = deg2rad(oftype(rx,270) - arx) return -copysign(cos(y),rx) else y = deg2rad(rx - copysign(oftype(rx,360),rx)) return sin(y) end end"

Quote (cosd implementation): "function cosd(x::Real) if isinf(x) return throw_finite_domainerror(:cosd, x) elseif isnan(x) return x end rx = abs(float(rem(x,360))) rx isa IEEEFloat && return cosd(rx) if rx <= oftype(rx,45) return cos(deg2rad(rx)) elseif rx < oftype(rx,135) y = deg2rad(oftype(rx,90) - rx) return sin(y) elseif rx <= oftype(rx,225) y = deg2rad(oftype(rx,180) - rx) return -cos(y) elseif rx < oftype(rx,315) y = deg2rad(rx - oftype(rx,270)) return sin(y) else y = deg2rad(oftype(rx,360) - rx) return cos(y) end end"

Quote: "tand(x::Real) = sind(x) / cosd(x)"

Quote (docstring fragment for the degree functions): "of x, where x is in degrees. Throw a DomainError if isinf(x), return a T(NaN) if isnan(x)."

### 4.2 OpenCL - pi-scaled functions and their edge cases

Source: https://registry.khronos.org/OpenCL/specs/3.0-unified/html/OpenCL_C.html (accessed 2026-12-12)

Quote: "The edge case behavior of the math functions shall conform to sections F.9 and G.6 of the C99 Specification, except where noted below."

Quote: "All functions that return a NaN should return a quiet NaN."

Quote: "The usual allowances for rounding error or flushing behavior shall not apply for those values for which section F.9 of the C99 Specification , or the additional requirements and edge case behavior below (and similar sections for other floating-point precisions) prescribe a result ... Those values shall produce exactly the prescribed answers, and no other."

Quote: "Where the +- symbol is used, the sign shall be preserved. For example, sin (+-0) = +-0 shall be interpreted to mean sin (+0) is +0 and sin (-0) is -0."

Quote: "acospi (1) = +0."

Quote: "acospi ( x ) returns a NaN for | x | > 1."

Quote: "asinpi (+-0) = +-0."

Quote: "asinpi ( x ) returns a NaN for | x | > 1."

Quote: "atanpi (+-0) = +-0."

Quote: "atanpi (+-inf) = +-0.5."

Quote: "atan2pi (+-0, -0) = +-1."
Quote: "atan2pi (+-0, +0) = +-0."
Quote: "atan2pi (+-0, x ) returns +-1 for x < 0."
Quote: "atan2pi (+-0, x ) returns +-0 for x > 0."
Quote: "atan2pi ( y , +-0) returns -0.5 for y < 0."
Quote: "atan2pi ( y , +-0) returns 0.5 for y > 0."
Quote: "atan2pi (+-y, -inf) returns +-1 for finite y > 0."
Quote: "atan2pi (+-y, +inf) returns +-0 for finite y > 0."
Quote: "atan2pi (+-inf, x ) returns +-0.5 for finite x ."
Quote: "atan2pi (+-inf, -inf) returns +-0.75."
Quote: "atan2pi (+-inf, +inf) returns +-0.25."








Quote (function table): "gentype cospi (gentype x ) Compute cos (pi x )."

Quote (function table): "gentype atan2pi (gentype y , gentype x ) Compute atan2 ( y , x ) / pi."

### 4.3 Class A - OpenSCAD: trig arguments in degrees

Source: https://en.wikibooks.org/wiki/OpenSCAD_User_Manual/Mathematical_Functions (accessed 2026-12-12)

Quote (cos section): "Mathematical cosine function." and parameter line "Number. Angle in degrees."

Quote (sin section): "Mathematical sine function." and parameter line "Number. Angle in degrees."

Quote (tan section): "Mathematical tangent function." and parameter line "Number. Angle in degrees."

Quote (usage example): "echo(360*i/6, sin(360*i/6)*80, cos(360*i/6)*80);"

### 4.4 Class A - FreeCAD: trig arguments in degrees by default

Source: https://wiki.freecad.org/Expressions (accessed 2026-12-12)

Quote: "Trigonometric functions use degree as their default unit. For radians add rad following the first value in an expression. So e.g. cos(45) is the same as cos(pi rad / 4) . Expressions in degrees can use either deg or deg-sign , e.g. 360deg - atan2(3; 4) or 360deg-sign - atan2(3; 4) . If an expression is without units and needs to be converted to degrees or radians for compatibility, multiply by 1deg , 1deg-sign or 1rad"

Quote (function list): "acos(x)", "asin(x)", "atan(x)", "atan2(y; x)", "cos(x)", "sin(x)", "tan(x)"

Quote: "Angle between two vectors in degrees."

Quote (unit list): "Degree ; alternative to the unit deg", "Radian", "Gradian", "Steradian"

### 4.5 Class A - KiCad: an angle type carrying degrees, tenths of a degree and radians

Source: https://docs.kicad.org/doxygen/classEDA__ANGLE.html (accessed 2026-12-12)

Quote: "Angles can be created in degrees, 1/10ths of a degree, or radians, and read as any of the angle types."

Quote: "Construct an EDA_ANGLE in degrees."

Quote (member list): "double AsDegrees () const", "int AsTenthsOfADegree () const", "double AsRadians () const", "bool IsCardinal () const", "bool IsCardinal90 () const", "double Sin () const", "double Cos () const", "double Tan () const", "EDA_ANGLE Normalize ()", "EDA_ANGLE Normalized () const", "EDA_ANGLE NormalizeNegative ()", "EDA_ANGLE Normalize90 ()", "EDA_ANGLE Normalize180 ()", "EDA_ANGLE Normalize720 ()"

Quote: "Referenced by Arccos(), Arcsin(), Arctan(), Arctan2(), EDA_ANGLE()"

### 4.6 Class A - CGAL: angle classification without a transcendental evaluation

Source: https://doc.cgal.org/latest/Kernel_23/group__angle__grp.html (accessed 2026-12-12)

Quote: "returns CGAL::OBTUSE , CGAL::RIGHT or CGAL::ACUTE depending on the angle formed by the two vectors u and v ."

Quote: "returns CGAL::OBTUSE , CGAL::RIGHT or CGAL::ACUTE depending on the angle formed by the three points p , q , r ( q being the vertex of the angle)."

### 4.7 Class A - Clipper2 and its Rust port: integer coordinates and platform-dependent C++ results

Source: https://crates.io/crates/clipper2-rust (accessed 2026-12-12)

Quote: "Path64/Paths64: Integer coordinates using i64 - recommended for precision"

Quote: "Multiple Precision: Integer (i64) and floating-point (f64) coordinate support"

Quote: "The crate requires the default floating-point environment (round-to-nearest, ties-to-even; exceptions disabled) whenever Rust code runs, including on return from native callbacks. Unlike C++ Clipper2, whose rounding honours the current rounding mode, Rust assumes this environment, and running it in another mode is undefined behaviour on hard-float targets."

Quote: "round_to_int64 (which get_line_intersect_pt and integral get_closest_point_on_segment also use) saturates values outside the i64 range and takes NaN to 0 on every target; C++ has no defined result there, and its binaries differ by platform."

Quote: "FromF64::from_f64 for i64 (used by scale_path, scale_rect, transform_path, translate_point and Point * f64) saturates on every target (NaN gives 0)."

Quote: "This port is feature-complete - it ports Clipper2 C++ 3.0.0, and its clipping, PolyTree and offsetting output has been verified against that C++ implementation (in the default floating-point environment described below)."

## 5. Cross-platform floating-point determinism

### 5.1 Class C - SLEEF: identical results across architectures

Source: https://sleef.org/ (accessed 2026-12-12)

Quote: "These functions return deterministic values across all architectures. That is, they are designed to return exactly the same value for the same argument even on different architectures."

Quote: "The library contains implementations of all C99 real FP math functions in double precision and single precision. Different accuracy of the results can be chosen for a subset of the elementary functions; for this subset there are versions with up to 1 ULP error (which is the maximum error, not the average) and even faster versions with a few ULPs of error bounds. For non-finite inputs and outputs, the functions return correct results as specified in the C99 standard."

Quote: "All the functions in the library are thoroughly tested and confirmed that the evaluation error is within the designed limit by comparing the returned values against high-precision evaluation using the GNU MPFR Library."

### 5.2 Class D - Python: thin wrappers over the platform C library

Source: https://docs.python.org/3/library/math.html (accessed 2026-12-12)

Quote: "CPython implementation detail: The math module consists mostly of thin wrappers around the platform C math library functions. Behavior in exceptional cases follows Annex F of the C99 standard where appropriate. The current implementation will raise ValueError for invalid operations like sqrt(-1.0) or log(0.0)"

Quote (math.fsum): "The algorithm's accuracy depends on IEEE-754 arithmetic guarantees and the typical case where the rounding mode is half-even. On some non-Windows builds, the underlying C library uses extended precision addition and may occasionally double-round an intermediate sum causing it to be off in its least significant bit."

Quote (math.atan2): "Return atan(y / x), in radians. The result is between -pi and pi. The vector in the plane from the origin to point (x, y) makes this angle with the positive X axis."

### 5.3 Class D - Rust: precision declared non-deterministic

Source: https://doc.rust-lang.org/std/primitive.f64.html (accessed 2026-12-12)

Quote (section "Unspecified precision", repeated on several methods of the f64 primitive): "The precision of this function is non-deterministic. This means it varies by platform, Rust version, and can even differ within the same execution from one invocation to the next."

Quote: "However, if an input is a signaling NaN, then the result is non-deterministically either a NaN or the result that the corresponding quiet NaN would produce."

Source: https://github.com/rust-lang/libm (accessed 2026-12-12)

Quote: "A port of MUSL's libm to Rust."

Quote: "Note The libm crate has been merged into the compiler-builtins repository."

### 5.4 Class C - deterministic portable implementations of the function set

Source: https://raw.githubusercontent.com/JuliaLang/julia/master/base/special/trig.jl (accessed 2026-12-12)

Quote: "Float16, Float32 and Float64 sin/cos/sincos/tan, the corresponding functions of pi*x (sinpi, ...) and of x in degrees (sind, ...), based on CORE-MATH's sinf/cosf (https://core-math.gitlabpages.inria.fr/, MIT licensed). ... Float16 is computed in Float32 and Float32 in Float64, so each result is rounded only once at the end; Float64 uses hi + lo table entries and fma-based error terms instead."

Source: https://docs.oracle.com/javase/8/docs/api/java/lang/StrictMath.html (accessed 2026-12-12)

Quote: "These algorithms, which are written in the C programming language, are then to be understood as executed with all floating-point operations following the rules of Java floating-point arithmetic."

### 5.5 Compiler-level contraction and optimisation settings

Source: https://learn.microsoft.com/en-us/cpp/build/reference/fp-specify-floating-point-behavior (accessed 2026-12-12)

Quote: "The /fp:contract option allows the compiler to generate floating-point contractions when you specify the /fp:precise and /fp:except options. A contraction is a machine instruction that combines floating-point operations, such as Fused-Multiply-Add (FMA). FMA, defined as a basic operation by IEEE-754, doesn't round the intermediate product before the addition, so the result can differ from separate"

Quote: "By default, the /fp:fast option enables /fp:contract . The /fp:contract option isn't compatible with /fp:strict ."

Quote: "The /fp:contract option is new in Visual Studio 2022."

Quote: "Under /fp:precise , the compiler preserves the source expression ordering and rounding properties of floating-point code when it generates and optimizes object code for the target machine."

Quote: "The compiler doesn't perform algebraic transformations on floating-point expressions, such as reassociation or distribution, unless it can guarantee the transformation produces a bitwise identical result. Expressions that involve special values (NaN, +infinity, -infinity, -0.0) are processed according to IEEE-754 specifications."

Quote: "In versions of Visual Studio before Visual Studio 2022, the /fp:precise behavior defaulted to fp_contract(on) ."

Quote: "In versions of Visual Studio starting with Visual Studio 2022, the /fp:precise behavior defaults to fp_contract(off) ."

Quote: "The compiler provides three pragma directives to override the floating-point behavior specified on the command line: float_control , fenv_access , and fp_contract ."

Source: https://gcc.gnu.org/onlinedocs/gcc/Optimize-Options.html (accessed 2026-12-12)

Quote: "-ffp-contract=off disables floating-point expression contraction. -ffp-contract=fast enables floating-point expression contraction such as forming of fused multiply-add operations if the target has native support for them. -ffp-contract=on enables floating-point expression contraction if allowed by the language standard."

Quote: "The default is -ffp-contract=off for C in a standards compliant mode (-std=c11 or similar), -ffp-contract=fast otherwise."

Source: https://clang.llvm.org/docs/UsersManual.html (accessed 2026-12-12)

Quote: "ffp-contract | {on, off, fast, fast-honor-pragmas}"

Quote: "-ffast-math also defines the __FAST_MATH__ preprocessor macro. Some math libraries recognize this macro and change their behavior. With the exception of -ffp-contract=fast, using any of the options below to disable any of the individual optimizations in -ffast-math will cause __FAST_MATH__ to no longer be set."

Quote: "There is ambiguity about how -ffp-contract, -ffast-math, and -fno-fast-math behave when combined. To keep the value of -ffp-contract consistent, we define this set of rules:"

Quote: "-ffast-math causes crtfastmath.o to be linked with code unless -shared or -mno-daz-ftz is present."

Source: https://git.musl-libc.org/cgit/musl/plain/src/math/__rem_pio2.c (accessed 2026-12-12)

Quote: "#if FLT_EVAL_METHOD==0 || FLT_EVAL_METHOD==1 #define EPS DBL_EPSILON #elif FLT_EVAL_METHOD==2 #define EPS LDBL_EPSILON #endif"

## 6. Side-by-side view of the 2D CAD and geometric kernel precedents

| System | Source of the statement | Angle / trig contract as published |
| --- | --- | --- |
| OpenSCAD | https://en.wikibooks.org/wiki/OpenSCAD_User_Manual/Mathematical_Functions (accessed 2026-12-12) | "Number. Angle in degrees." for cos, sin and tan |
| FreeCAD | https://wiki.freecad.org/Expressions (accessed 2026-12-12) | "Trigonometric functions use degree as their default unit. For radians add rad following the first value in an expression." |
| KiCad | https://docs.kicad.org/doxygen/classEDA__ANGLE.html (accessed 2026-12-12) | "Angles can be created in degrees, 1/10ths of a degree, or radians, and read as any of the angle types." with members "AsDegrees", "AsTenthsOfADegree", "AsRadians", "IsCardinal", "IsCardinal90", "Sin", "Cos", "Tan", "Normalize", "Normalize90", "Normalize180", "Normalize720" |
| CGAL | https://doc.cgal.org/latest/Kernel_23/group__angle__grp.html (accessed 2026-12-12) | "returns CGAL::OBTUSE , CGAL::RIGHT or CGAL::ACUTE depending on the angle formed by the two vectors u and v ." |
| Clipper2 (Rust port) | https://crates.io/crates/clipper2-rust (accessed 2026-12-12) | "Path64/Paths64: Integer coordinates using i64 - recommended for precision" and "C++ has no defined result there, and its binaries differ by platform." |

## 7. Items with fewer or no verified precedents

The following topics were searched for in 2D CAD systems and geometric kernels, and no verified precedent was found in the sources retrieved for this report. Each entry lists what was looked for and what is missing.

1. A published <= 1 ULP (or <= 0.5 ULP) accuracy contract for sin, cos, tan, asin, acos, atan, atan2 or hypot inside a 2D CAD system or geometric kernel. Precedents found are all Class B or Class C (cppreference notes, glibc manual, fdlibm, LLVM-libc, Java, OpenCL, CORE-MATH, SLEEF).
2. A published cross-platform bit-identical guarantee for trigonometric results inside a 2D CAD system or geometric kernel. Precedents found are Class C or Class D (SLEEF, Java StrictMath, Julia via CORE-MATH, Rust libm).
3. A documented NaN, +-Inf, +-0, subnormal or overflow/underflow contract for trig functions inside a 2D CAD system or geometric kernel. Precedents found are Class B and Class C only (cppreference, POSIX, Java, OpenCL, CUDA, musl, fdlibm).
4. A documented choice between Cody-Waite style reduction and Payne-Hanek style reduction inside a 2D CAD system or geometric kernel. Precedents found are Class C only (fdlibm e_rem_pio2.c and k_rem_pio2.c, musl __rem_pio2.c, Julia trig.jl).
5. A documented hypot(inf, NaN) precedence rule or atan2(+-0, +-0) table inside a 2D CAD system or geometric kernel. Precedents found are Class B and Class C only (cppreference, POSIX, Java, OpenCL, CUDA).
6. An explicit sincos (simultaneous sine and cosine) accuracy contract in a 2D CAD system or geometric kernel. The only verified precedent is Class B/C: OpenCL "sincos | <= 4 ulp for sine and cosine values" and Java's per-function 1 ulp statements.
7. A documented subnormal or large-angle behaviour for asin/acos/atan inside a 2D CAD system or geometric kernel: none found.

Sources that could not be retrieved or verified in this session, and are therefore not quoted anywhere above:

- https://inria.hal.science/hal-03141101 (the glibc accuracy analysis cited by the glibc manual): the host returned an anti-bot interstitial page, so no quote from the paper itself is used.
- https://docs.nvidia.com/cuda/cuda-c-programming-guide/ (Mathematical Functions Appendix, the accuracy tables the CUDA math API pages point to): not retrieved.
- https://learn.microsoft.com/en-us/cpp/c-runtime-library/reference/atan2-atan2f-atan2l (MSVC atan2 reference): returned a not-found page in this session.
- https://www.boost.org/doc/libs/1_86_0/libs/math/doc/html/math_toolkit/overview/accuracy.html (Boost.Math accuracy page): retrieval failed in this session.
- https://github.com/INRIA/core-math and https://core-math.github.io/: retrieval failed in this session; the CORE-MATH statements above come from https://core-math.gitlabpages.inria.fr/.
- https://www.netlib.org/fdlibm/e_sin.c: retrieval failed in this session.
- https://dev.opencascade.org/doc/refman/html/classgp___dir2d.html (OpenCASCADE reference manual): not obtained.
- A Rust f64::sin entry carrying the "Unspecified precision" note: seen only in a search-engine result snippet, not confirmed by reading the page in this session. The quoted "Unspecified precision" text above is taken from the retrieved page text of https://doc.rust-lang.org/std/primitive.f64.html.

## 8. Source list (all accessed 2026-12-12)

Class A - 2D CAD systems and geometric kernels:

- https://en.wikibooks.org/wiki/OpenSCAD_User_Manual/Mathematical_Functions
- https://wiki.freecad.org/Expressions
- https://docs.kicad.org/doxygen/classEDA__ANGLE.html
- https://doc.cgal.org/latest/Kernel_23/group__angle__grp.html
- https://crates.io/crates/clipper2-rust

Class B - standards and language documentation:

- https://en.cppreference.com/w/c/numeric/math/sin
- https://en.cppreference.com/w/c/numeric/math/cos
- https://en.cppreference.com/w/c/numeric/math/tan
- https://en.cppreference.com/w/c/numeric/math/asin
- https://en.cppreference.com/w/c/numeric/math/acos
- https://en.cppreference.com/w/c/numeric/math/atan
- https://en.cppreference.com/w/c/numeric/math/atan2
- https://en.cppreference.com/w/c/numeric/math/hypot
- https://pubs.opengroup.org/onlinepubs/9699919799/functions/sin.html
- https://pubs.opengroup.org/onlinepubs/9699919799/functions/atan2.html
- https://registry.khronos.org/OpenCL/specs/3.0-unified/html/OpenCL_C.html
- https://docs.nvidia.com/cuda/archive/12.4.1/cuda-math-api/group__CUDA__MATH__SINGLE.html
- https://docs.oracle.com/javase/8/docs/api/java/lang/Math.html
- https://docs.oracle.com/javase/8/docs/api/java/lang/StrictMath.html

Class C - math libraries and deterministic-math projects:

- https://sourceware.org/glibc/manual/latest/html_node/Errors-in-Math-Functions.html
- https://www.netlib.org/fdlibm/readme
- https://www.netlib.org/fdlibm/e_rem_pio2.c
- https://www.netlib.org/fdlibm/k_rem_pio2.c
- https://git.musl-libc.org/cgit/musl/plain/src/math/tan.c
- https://git.musl-libc.org/cgit/musl/plain/src/math/__rem_pio2.c
- https://libc.llvm.org/headers/math/index.html
- https://core-math.gitlabpages.inria.fr/
- https://sleef.org/
- https://docs.julialang.org/en/v1/base/math/
- https://raw.githubusercontent.com/JuliaLang/julia/master/base/special/trig.jl
- https://github.com/rust-lang/libm

Class D - general-purpose runtimes:

- https://docs.python.org/3/library/math.html
- https://doc.rust-lang.org/std/primitive.f64.html
- https://learn.microsoft.com/en-us/cpp/build/reference/fp-specify-floating-point-behavior
- https://gcc.gnu.org/onlinedocs/gcc/Optimize-Options.html
- https://clang.llvm.org/docs/UsersManual.html
