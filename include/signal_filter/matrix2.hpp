#pragma once

#include <cmath>
#include <stdexcept>

namespace signal_filter {

// Small, auditable fixed-size linear algebra types. Keeping this explicit makes
// every Kalman prediction/update operation inspectable without a dependency.
struct Vec2 {
    double x{0.0};
    double y{0.0};
    Vec2 operator+(const Vec2& rhs) const { return {x + rhs.x, y + rhs.y}; }
    Vec2 operator-(const Vec2& rhs) const { return {x - rhs.x, y - rhs.y}; }
    Vec2 operator*(double scalar) const { return {x * scalar, y * scalar}; }
};

struct Mat2 {
    double a00{0.0}, a01{0.0}, a10{0.0}, a11{0.0};

    static Mat2 identity() { return {1.0, 0.0, 0.0, 1.0}; }
    Mat2 operator+(const Mat2& rhs) const {
        return {a00 + rhs.a00, a01 + rhs.a01, a10 + rhs.a10, a11 + rhs.a11};
    }
    Mat2 operator-(const Mat2& rhs) const {
        return {a00 - rhs.a00, a01 - rhs.a01, a10 - rhs.a10, a11 - rhs.a11};
    }
    Mat2 operator*(double scalar) const { return {a00 * scalar, a01 * scalar, a10 * scalar, a11 * scalar}; }
    Vec2 operator*(const Vec2& v) const { return {a00 * v.x + a01 * v.y, a10 * v.x + a11 * v.y}; }
    Mat2 operator*(const Mat2& rhs) const {
        return {a00 * rhs.a00 + a01 * rhs.a10, a00 * rhs.a01 + a01 * rhs.a11,
                a10 * rhs.a00 + a11 * rhs.a10, a10 * rhs.a01 + a11 * rhs.a11};
    }
    Mat2 transpose() const { return {a00, a10, a01, a11}; }
};

inline Mat2 outer(const Vec2& a, const Vec2& b) {
    return {a.x * b.x, a.x * b.y, a.y * b.x, a.y * b.y};
}

inline Mat2 symmetrize(const Mat2& m) {
    const double off_diagonal = 0.5 * (m.a01 + m.a10);
    return {m.a00, off_diagonal, off_diagonal, m.a11};
}

}  // namespace signal_filter
