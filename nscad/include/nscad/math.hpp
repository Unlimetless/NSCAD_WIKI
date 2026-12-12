// NSCAD 2D CAD Kernel - Deterministic Trigonometric Math Functions
#ifndef NSCAD_MATH_HPP
#define NSCAD_MATH_HPP

namespace nscad::kernel::math {

// Deterministic sine of x (radians).
// Accuracy: <= 1 ULP for |x| <= 1048576.0 (2^20).
// Valid range: |x| <= 1048576.0 (2^20).
// NaN behavior: returns quiet NaN for |x| > 2^20, +/-Inf, or NaN.
double sin(double x);

// Deterministic cosine of x (radians).
// Accuracy: <= 1 ULP for |x| <= 1048576.0 (2^20).
// Valid range: |x| <= 1048576.0 (2^20).
// NaN behavior: returns quiet NaN for |x| > 2^20, +/-Inf, or NaN.
double cos(double x);

// Simultaneous deterministic sine and cosine of x (radians).
// Accuracy: <= 1 ULP for |x| <= 1048576.0 (2^20); bit-identical to sin(x) and cos(x).
// Valid range: |x| <= 1048576.0 (2^20).
// NaN behavior: sets both out_sin and out_cos to quiet NaN for |x| > 2^20, +/-Inf, or NaN.
void sincos(double x, double& out_sin, double& out_cos);

// Kernel rotations and cardinal bounds call this radian entry (or
// detail::sincos_reduced, which delegates here for |x| <= 2^20).
// They do not call sincos_deg. A right angle is sincos(fl(pi/2)), whose
// cosine is the residual 0x3c91a62633145c07, not exact 0.
// sin_deg(90) and cos_deg(90) are exact 1 and 0.

// Deterministic sine of deg (degrees).
// Accuracy: exact at multiples of 90 degrees; <= 1 ULP for |deg| <= 1.0e9.
// Valid range: |deg| <= 1.0e9.
// NaN behavior: returns quiet NaN for |deg| > 1.0e9, +/-Inf, or NaN.
double sin_deg(double deg);

// Deterministic cosine of deg (degrees).
// Accuracy: exact at multiples of 90 degrees; <= 1 ULP for |deg| <= 1.0e9.
// Valid range: |deg| <= 1.0e9.
// NaN behavior: returns quiet NaN for |deg| > 1.0e9, +/-Inf, or NaN.
double cos_deg(double deg);

// Simultaneous deterministic sine and cosine of deg (degrees).
// Accuracy: exact at multiples of 90 degrees; <= 1 ULP for |deg| <= 1.0e9;
// bit-identical to sin_deg(deg) and cos_deg(deg).
// Valid range: |deg| <= 1.0e9.
// NaN behavior: sets both out_sin and out_cos to quiet NaN for |deg| > 1.0e9, +/-Inf, or NaN.
void sincos_deg(double deg, double& out_sin, double& out_cos);

// Deterministic tangent of x (radians).
// Accuracy: <= 1 ULP for |x| <= 1048576.0 (2^20).
// Valid range: |x| <= 1048576.0 (2^20).
// NaN behavior: returns quiet NaN for |x| > 2^20, +/-Inf, or NaN.
double tan(double x);

// Deterministic arc tangent of x (radians), result in [-pi/2, pi/2].
// Accuracy: <= 1 ULP over all finite doubles.
// Valid range: all real numbers and +/-Inf (+/-pi/2).
// NaN behavior: returns quiet NaN for NaN.
double atan(double x);

// Deterministic two-argument arc tangent of y/x (radians), result in [-pi, pi].
// Accuracy: <= 1 ULP over all finite pairs.
// Valid range: all finite and infinite pairs (following IEEE/fdlibm sign rules).
// NaN behavior: returns quiet NaN if either y or x is NaN.
double atan2(double y, double x);

// Deterministic arc sine of x (radians), result in [-pi/2, pi/2].
// Accuracy: <= 1 ULP over [-1.0, 1.0].
// Valid range: |x| <= 1.0.
// NaN behavior: returns quiet NaN for |x| > 1.0, +/-Inf, or NaN.
double asin(double x);

// Deterministic arc cosine of x (radians), result in [0, pi].
// Accuracy: <= 1 ULP over [-1.0, 1.0].
// Valid range: |x| <= 1.0.
// NaN behavior: returns quiet NaN for |x| > 1.0, +/-Inf, or NaN.
double acos(double x);

// Deterministic Euclidean norm sqrt(x*x + y*y) without spurious overflow/underflow.
// Accuracy: <= 1 ULP over all finite pairs; exact for hypot(x, 0) = |x|.
// Valid range: all finite and infinite pairs; (+/-Inf, NaN) -> +Inf.
// NaN behavior: returns quiet NaN if either argument is NaN and neither is +/-Inf.
double hypot(double x, double y);

} // namespace nscad::kernel::math

#endif // NSCAD_MATH_HPP
