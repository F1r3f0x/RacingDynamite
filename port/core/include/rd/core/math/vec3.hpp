#ifndef RD_CORE_MATH_VEC3_HPP
#define RD_CORE_MATH_VEC3_HPP

#include <rd/core/types.hpp>
#include "../../../../../../decomp/include/math3d.h"

namespace rd {

// Use the C layout directly and retain zero initialization for default vectors.
struct Vec3d : ::Vec3d {
    constexpr Vec3d(f64 x = 0, f64 y = 0, f64 z = 0) noexcept : ::Vec3d{x, y, z} {}
};
static_assert(sizeof(Vec3d) == 3 * sizeof(f64) && std::is_standard_layout_v<Vec3d>);

f64 vec3_dot(const Vec3d& a, const Vec3d& b) noexcept;
void vec3_cross(const Vec3d& a, const Vec3d& b, Vec3d& out) noexcept;
f64 vec3_distance_sq(const Vec3d& a, const Vec3d& b) noexcept;
f64 vec3_distance(const Vec3d& a, const Vec3d& b) noexcept;
f64 vec3_length(const Vec3d& v) noexcept;
void vec3_scale_div(Vec3d& v, f32 scale) noexcept;
void vec3_scale_mul(Vec3d& v, f32 scale) noexcept;
void vec3_normalize(Vec3d& v) noexcept;
void vec3_sub(Vec3d& a, const Vec3d& b) noexcept;
const Vec3d& vec3_add(Vec3d& a, const Vec3d& b) noexcept;
f64 vec3_normalized_diff_dot(const Vec3d& target, const Vec3d& a, const Vec3d& b) noexcept;
void vec3_compute_normal(const Vec3d& a, const Vec3d& b, const Vec3d& c, Vec3d& out) noexcept;

} // namespace rd

#endif // RD_CORE_MATH_VEC3_HPP
