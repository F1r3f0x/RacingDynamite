#include <rd/core/math/vec3.hpp>

#include <cmath>

namespace rd {

f64 vec3_dot(const Vec3d& a, const Vec3d& b) noexcept {
    // Preserve original evaluation order: (y*y + z*z) + x*x.
    return ((a.y * b.y) + (a.z * b.z)) + (a.x * b.x);
}

void vec3_cross(const Vec3d& a, const Vec3d& b, Vec3d& out) noexcept {
    out.x = a.y * b.z - b.y * a.z;
    out.y = b.x * a.z - a.x * b.z;
    out.z = a.x * b.y - b.x * a.y;
}

f64 vec3_distance_sq(const Vec3d& a, const Vec3d& b) noexcept {
    f64 dy = a.y - b.y;
    const f64 dz = a.z - b.z;
    const f64 dx = a.x - b.x;
    dy = dy * dy;
    dy += dz * dz;
    dy += dx * dx;
    return dy;
}

f64 vec3_distance(const Vec3d& a, const Vec3d& b) noexcept {
    return std::sqrt(vec3_distance_sq(a, b));
}

f64 vec3_length(const Vec3d& v) noexcept {
    f64 squared = v.x * v.x;
    squared += v.y * v.y;
    squared += v.z * v.z;
    return std::sqrt(squared);
}

void vec3_scale_div(Vec3d& v, f32 scale) noexcept {
    const f64 d = static_cast<f64>(scale);
    v.x /= d;
    v.y /= d;
    v.z /= d;
}

void vec3_scale_mul(Vec3d& v, f32 scale) noexcept {
    const f64 d = static_cast<f64>(scale);
    v.x *= d;
    v.y *= d;
    v.z *= d;
}

void vec3_normalize(Vec3d& v) noexcept {
    const f32 len = static_cast<f32>(vec3_length(v));
    if (len != 0.0f) {
        vec3_scale_div(v, len);
    }
}

void vec3_sub(Vec3d& a, const Vec3d& b) noexcept {
    a.x -= b.x;
    a.y -= b.y;
    a.z -= b.z;
}

const Vec3d& vec3_add(Vec3d& a, const Vec3d& b) noexcept {
    a.x = b.x + a.x;
    a.y = b.y + a.y;
    a.z = b.z + a.z;
    return b;
}

f64 vec3_normalized_diff_dot(const Vec3d& target, const Vec3d& a, const Vec3d& b) noexcept {
    Vec3d tmp = a;
    vec3_sub(tmp, b);
    vec3_normalize(tmp);
    return vec3_dot(tmp, target);
}

void vec3_compute_normal(const Vec3d& a, const Vec3d& b, const Vec3d& c, Vec3d& out) noexcept {
    Vec3d v1 = a;
    Vec3d v2 = c;
    vec3_sub(v1, b);
    vec3_sub(v2, b);
    vec3_normalize(v1);
    vec3_normalize(v2);
    vec3_cross(v1, v2, out);
}

} // namespace rd
