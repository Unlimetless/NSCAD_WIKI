// NSCAD 2D CAD Kernel - Transform2D implementation.
#include "nscad/transform2d.hpp"
#include "nscad/entities.hpp"
#include "nscad/math.hpp"
#include "internal/angle_reduce.hpp"
#include <algorithm>
#include <cmath>
#include <limits>

namespace nscad::kernel {

Transform2D Transform2D::from_block_insert(const CadEntity& ins, const CadBlock& blk) noexcept {
    double s = 0.0;
    double c = 0.0;
    detail::sincos_reduced(ins.rotation_rad(), s, c);
    const double m00 = ins.scale().x * c;
    const double m10 = ins.scale().x * s;
    const double m01 = -ins.scale().y * s;
    const double m11 = ins.scale().y * c;
    const double m02 = ins.insert_pt().x - (m00 * blk.base_point.x + m01 * blk.base_point.y);
    const double m12 = ins.insert_pt().y - (m10 * blk.base_point.x + m11 * blk.base_point.y);
    return Transform2D(m00, m01, m02, m10, m11, m12);
}

Transform2D Transform2D::translation(double dx, double dy) noexcept {
    return Transform2D(1.0, 0.0, dx,
                       0.0, 1.0, dy);
}

Transform2D Transform2D::rotation(double angle_rad) noexcept {
    double s = 0.0;
    double c = 0.0;
    detail::sincos_reduced(angle_rad, s, c);
    return Transform2D(c, -s, 0.0,
                       s,  c, 0.0);
}

Transform2D Transform2D::rotation(double angle_rad, const Point2D& pivot) noexcept {
    double s = 0.0;
    double c = 0.0;
    detail::sincos_reduced(angle_rad, s, c);
    const double tx = pivot.x - (c * pivot.x - s * pivot.y);
    const double ty = pivot.y - (s * pivot.x + c * pivot.y);
    return Transform2D(c, -s, tx,
                       s,  c, ty);
}

Transform2D Transform2D::scaling(double sx, double sy) noexcept {
    return Transform2D(sx,  0.0, 0.0,
                       0.0, sy,  0.0);
}

Transform2D Transform2D::scaling(double sx, double sy, const Point2D& pivot) noexcept {
    const double tx = pivot.x - sx * pivot.x;
    const double ty = pivot.y - sy * pivot.y;
    return Transform2D(sx,  0.0, tx,
                       0.0, sy,  ty);
}

Transform2D Transform2D::mirror_x() noexcept {
    // Reflect across X-axis: x' = x, y' = -y
    return Transform2D(1.0,  0.0, 0.0,
                       0.0, -1.0, 0.0);
}

Transform2D Transform2D::mirror_y() noexcept {
    // Reflect across Y-axis: x' = -x, y' = y
    return Transform2D(-1.0, 0.0, 0.0,
                        0.0, 1.0, 0.0);
}

Transform2D Transform2D::mirror(const Point2D& p1, const Point2D& p2) noexcept {
    const double dx = p2.x - p1.x;
    const double dy = p2.y - p1.y;
    const double len_sq = dx * dx + dy * dy;
    if (!(len_sq > 0.0) || !std::isfinite(len_sq) ||
        !std::isfinite(p1.x) || !std::isfinite(p1.y) ||
        !std::isfinite(p2.x) || !std::isfinite(p2.y)) {
        const double nan = std::numeric_limits<double>::quiet_NaN();
        return Transform2D(nan, nan, nan, nan, nan, nan);
    }

    const double inv_len = 1.0 / std::sqrt(len_sq);
    const double ux = dx * inv_len;
    const double uy = dy * inv_len;

    // Reflection across line through origin with unit direction (ux, uy):
    // R = [ ux^2 - uy^2    2*ux*uy    ]
    //     [ 2*ux*uy        uy^2 - ux^2 ]
    const double r00 = ux * ux - uy * uy;
    const double r01 = 2.0 * ux * uy;
    const double r10 = r01;
    const double r11 = uy * uy - ux * ux;

    // Shift to pivot p1: T(p1) * R * T(-p1)
    const double tx = p1.x - (r00 * p1.x + r01 * p1.y);
    const double ty = p1.y - (r10 * p1.x + r11 * p1.y);

    return Transform2D(r00, r01, tx,
                       r10, r11, ty);
}

Transform2D Transform2D::shear(double shx, double shy) noexcept {
    return Transform2D(1.0, shx, 0.0,
                       shy, 1.0, 0.0);
}

Transform2D Transform2D::operator*(const Transform2D& rhs) const noexcept {
    // [ a1 b1 tx1 ]   [ a2 b2 tx2 ]
    // [ c1 d1 ty1 ] * [ c2 d2 ty2 ]
    // [ 0  0  1   ]   [ 0  0  1   ]
    const double a1 = m_[0], b1 = m_[1], tx1 = m_[2];
    const double c1 = m_[3], d1 = m_[4], ty1 = m_[5];

    const double a2 = rhs.m_[0], b2 = rhs.m_[1], tx2 = rhs.m_[2];
    const double c2 = rhs.m_[3], d2 = rhs.m_[4], ty2 = rhs.m_[5];

    return Transform2D(
        a1 * a2 + b1 * c2,
        a1 * b2 + b1 * d2,
        a1 * tx2 + b1 * ty2 + tx1,

        c1 * a2 + d1 * c2,
        c1 * b2 + d1 * d2,
        c1 * tx2 + d1 * ty2 + ty1
    );
}

Transform2D Transform2D::inverse(bool* ok) const noexcept {
    const double det = determinant();
    // isfinite(det) runs before the cofactor divide. is_invertible() repeats
    // that check and applies the scale-relative test.
    if (!std::isfinite(det) || !is_invertible()) {
        if (ok) *ok = false;
        return identity();
    }

    const double inv_det = 1.0 / det;
    const double a = m_[0], b = m_[1], tx = m_[2];
    const double c = m_[3], d = m_[4], ty = m_[5];

    if (ok) *ok = true;
    return Transform2D(
         d * inv_det,
        -b * inv_det,
        (b * ty - d * tx) * inv_det,

        -c * inv_det,
         a * inv_det,
        (c * tx - a * ty) * inv_det
    );
}

// Reports why a matrix cannot be used, if it cannot.
KernelError Transform2D::validate() const noexcept {
    for (std::size_t i = 0; i < 6; ++i) {
        if (!std::isfinite(m_[i])) {
            return KernelError::InvalidCoordinates;
        }
    }
    if (!std::isfinite(determinant()) || !is_invertible()) {
        return KernelError::SingularTransform;
    }
    return KernelError::None;
}

bool Transform2D::is_identity(double eps) const noexcept {
    return std::abs(m_[0] - 1.0) <= eps &&
           std::abs(m_[1])       <= eps &&
           std::abs(m_[2])       <= eps &&
           std::abs(m_[3])       <= eps &&
           std::abs(m_[4] - 1.0) <= eps &&
           std::abs(m_[5])       <= eps;
}

Bounds2D Transform2D::transform_bounds(const Bounds2D& box) const noexcept {
    if (box.empty) {
        return Bounds2D();
    }

    const Point2D corners[4] = {
        transform(Point2D{box.min_pt.x, box.min_pt.y}),
        transform(Point2D{box.max_pt.x, box.min_pt.y}),
        transform(Point2D{box.max_pt.x, box.max_pt.y}),
        transform(Point2D{box.min_pt.x, box.max_pt.y})
    };
    for (const Point2D& corner : corners) {
        if (!std::isfinite(corner.x) || !std::isfinite(corner.y)) {
            return Bounds2D();
        }
    }

    Bounds2D result(corners[0], corners[0]);
    result.expand(corners[1]);
    result.expand(corners[2]);
    result.expand(corners[3]);
    return result;
}

std::vector<Point2D> Transform2D::transform_points(const std::vector<Point2D>& pts) const {
    std::vector<Point2D> result;
    result.reserve(pts.size());
    for (const auto& p : pts) {
        result.push_back(transform(p));
    }
    return result;
}

bool Transform2D::nearly_equals(const Transform2D& rhs, double eps) const noexcept {
    if (!std::isfinite(eps) || eps < 0.0) {
        return false;
    }
    for (std::size_t i = 0; i < 6; ++i) {
        if (!std::isfinite(m_[i]) || !std::isfinite(rhs.m_[i])) {
            return false;
        }
        if (std::abs(m_[i] - rhs.m_[i]) > eps) {
            return false;
        }
    }
    return true;
}

bool Transform2D::operator==(const Transform2D& rhs) const noexcept {
    return m_ == rhs.m_;
}

} // namespace nscad::kernel
