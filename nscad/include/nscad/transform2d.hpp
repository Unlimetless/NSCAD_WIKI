// NSCAD 2D CAD Kernel - 2D Affine Transformation (3x3 Matrix)
// Homogeneous coordinates matrix engine for translations, rotations,
// scaling, mirroring, shearing, chaining, and inversions.
#ifndef NSCAD_TRANSFORM2D_HPP
#define NSCAD_TRANSFORM2D_HPP

#include "geometry.hpp"
#include "precision.hpp"
#include <array>
#include <cmath>
#include <vector>

namespace nscad::kernel {

struct CadEntity;
struct CadBlock;

/// 2D Affine Transformation represented as a 3x3 homogeneous matrix:
/// [ m00  m01  m02 ]   [ x ]   [ m00*x + m01*y + m02 ]
/// [ m10  m11  m12 ] * [ y ] = [ m10*x + m11*y + m12 ]
/// [  0    0    1  ]   [ 1 ]   [          1          ]
///
/// Follows standard AutoCAD / ODA / SVG convention:
/// - Transforms points: P' = M * P
/// - Vector transformation ignores translation: V' = M_linear * V
/// - Composition: (A * B) * P = A * (B * P), i.e., B is applied first, then A.
class Transform2D {
public:
    // Default constructor: Identity transformation
    constexpr Transform2D() noexcept
        : m_{1.0, 0.0, 0.0,
             0.0, 1.0, 0.0} {}

    // Explicit 2x3 matrix coefficients constructor:
    // [ m00  m01  m02 ]
    // [ m10  m11  m12 ]
    constexpr Transform2D(double m00, double m01, double m02,
                          double m10, double m11, double m12) noexcept
        : m_{m00, m01, m02,
             m10, m11, m12} {}

    // Factory methods
    [[nodiscard]] static constexpr Transform2D identity() noexcept {
        return Transform2D();
    }

    [[nodiscard]] static Transform2D translation(double dx, double dy) noexcept;
    [[nodiscard]] static Transform2D translation(const Point2D& offset) noexcept {
        return translation(offset.x, offset.y);
    }

    // angle_rad is radians. The implementation calls detail::sincos_reduced,
    // which uses math::sincos inside 2^20. A 90-degree turn is not routed
    // through sin_deg/cos_deg, so cos(pi/2) keeps the radian residual above.
    // The degree API is the exact-cardinal path.
    [[nodiscard]] static Transform2D rotation(double angle_rad) noexcept;
    [[nodiscard]] static Transform2D rotation(double angle_rad, const Point2D& pivot) noexcept;

    [[nodiscard]] static Transform2D scaling(double s) noexcept {
        return scaling(s, s);
    }
    [[nodiscard]] static Transform2D scaling(double sx, double sy) noexcept;
    [[nodiscard]] static Transform2D scaling(double sx, double sy, const Point2D& pivot) noexcept;

    [[nodiscard]] static Transform2D mirror_x() noexcept; // Reflect across X-axis (y' = -y)
    [[nodiscard]] static Transform2D mirror_y() noexcept; // Reflect across Y-axis (x' = -x)
    // Line reflection through p1 and p2. A zero-length axis, or a non-finite
    // endpoint, returns a non-finite matrix. validate() reports
    // InvalidCoordinates. There is no point-reflection fallback.
    [[nodiscard]] static Transform2D mirror(const Point2D& p1, const Point2D& p2) noexcept;
    /// Builds the world transform of a block reference (INSERT).
    ///
    /// result = T(ins.insert_pt()) * R(ins.rotation_rad()) * S(ins.scale().x, ins.scale().y) * T(-blk.base_point)
    ///
    /// The block base point is mapped onto the insert point; a negative scale
    /// component mirrors the block about the corresponding axis.
    ///
    /// Precondition: ins was passed through valid_entity (finite insert point,
    /// finite rotation, finite and non-zero scale) and blk.base_point is
    /// finite (checked by add_block). No checks are performed here.
    [[nodiscard]] static Transform2D from_block_insert(const CadEntity& ins, const CadBlock& blk) noexcept;

    [[nodiscard]] static Transform2D shear(double shx, double shy) noexcept;

    // Element accessors
    [[nodiscard]] constexpr double m00() const noexcept { return m_[0]; }
    [[nodiscard]] constexpr double m01() const noexcept { return m_[1]; }
    [[nodiscard]] constexpr double m02() const noexcept { return m_[2]; }
    [[nodiscard]] constexpr double m10() const noexcept { return m_[3]; }
    [[nodiscard]] constexpr double m11() const noexcept { return m_[4]; }
    [[nodiscard]] constexpr double m12() const noexcept { return m_[5]; }

    // Translation components (aliases for m02, m12)
    [[nodiscard]] constexpr double tx() const noexcept { return m_[2]; }
    [[nodiscard]] constexpr double ty() const noexcept { return m_[5]; }
    [[nodiscard]] constexpr Point2D translation_vector() const noexcept { return {m_[2], m_[5]}; }

    // 9-element 3x3 row-major matrix:
    // [ m00, m01, m02, m10, m11, m12, 0, 0, 1 ]
    [[nodiscard]] constexpr std::array<double, 9> matrix3x3() const noexcept {
        return {m_[0], m_[1], m_[2],
                m_[3], m_[4], m_[5],
                0.0,   0.0,   1.0};
    }

    // Mathematical operations
    [[nodiscard]] constexpr double determinant() const noexcept {
        return m_[0] * m_[4] - m_[1] * m_[3];
    }

    // False when eps is negative or non-finite, or when det is non-finite.
    // Otherwise singular when abs(det) is not strictly greater than
    // eps * scale * scale, where scale is the largest absolute linear entry.
    // Default eps is policy::DET_EPS (dimensionless).
    [[nodiscard]] bool is_invertible(double eps = policy::DET_EPS) const noexcept {
        if (!std::isfinite(eps) || eps < 0.0) {
            return false;
        }
        const double det = determinant();
        if (!std::isfinite(det)) {
            return false;
        }
        double scale = std::abs(m_[0]);
        const double e1 = std::abs(m_[1]);
        const double e3 = std::abs(m_[3]);
        const double e4 = std::abs(m_[4]);
        if (e1 > scale) {
            scale = e1;
        }
        if (e3 > scale) {
            scale = e3;
        }
        if (e4 > scale) {
            scale = e4;
        }
        return std::abs(det) > eps * scale * scale;
    }

    // Validates the matrix without changing it.
    // Returns KernelError::InvalidCoordinates if any of the six matrix entries
    // is not finite (NaN or infinity), KernelError::SingularTransform if the
    // determinant is non-finite or is_invertible() is false, and
    // KernelError::None when the matrix is usable.
    [[nodiscard]] KernelError validate() const noexcept;

    // Validates both the input matrix and the computed inverse via validate().
    // If either fails (non-finite entry, singular determinant, or overflowing
    // inverse), sets *ok = false (when ok is non-null) and returns identity().
    [[nodiscard]] Transform2D inverse(bool* ok = nullptr) const noexcept;

    // Equivalent to nearly_equals(identity(), eps): returns false when eps is
    // non-finite or negative, or when any matrix entry is non-finite.
    [[nodiscard]] bool is_identity(double eps = policy::GEOMETRIC_EPS) const noexcept;

    // Composition / Multiplication
    [[nodiscard]] Transform2D operator*(const Transform2D& rhs) const noexcept;
    Transform2D& operator*=(const Transform2D& rhs) noexcept {
        *this = *this * rhs;
        return *this;
    }

    // Geometry application
    [[nodiscard]] Point2D transform(const Point2D& pt) const noexcept {
        return {m_[0] * pt.x + m_[1] * pt.y + m_[2],
                m_[3] * pt.x + m_[4] * pt.y + m_[5]};
    }

    [[nodiscard]] Point2D operator*(const Point2D& pt) const noexcept {
        return transform(pt);
    }

    // Linear transform only (ignores translation; transforms directional vectors)
    [[nodiscard]] Point2D transform_vector(const Point2D& vec) const noexcept {
        return {m_[0] * vec.x + m_[1] * vec.y,
                m_[3] * vec.x + m_[4] * vec.y};
    }

    // Empty input stays empty. A non-finite mapped corner returns an empty box.
    // Finite corners are not used to fill a smaller box.
    [[nodiscard]] Bounds2D transform_bounds(const Bounds2D& box) const noexcept;

    [[nodiscard]] std::vector<Point2D> transform_points(const std::vector<Point2D>& pts) const;

    // Equality comparisons
    // False when eps is non-finite or negative, or when any entry of either
    // matrix is non-finite. Finite entries match when no absolute difference
    // is strictly greater than eps. +0 and -0 match.
    [[nodiscard]] bool nearly_equals(const Transform2D& rhs, double eps = policy::GEOMETRIC_EPS) const noexcept;
    [[nodiscard]] bool operator==(const Transform2D& rhs) const noexcept;
    [[nodiscard]] bool operator!=(const Transform2D& rhs) const noexcept { return !(*this == rhs); }

private:
    std::array<double, 6> m_{1.0, 0.0, 0.0, 0.0, 1.0, 0.0};
};

} // namespace nscad::kernel

#endif // NSCAD_TRANSFORM2D_HPP
