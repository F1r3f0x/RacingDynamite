#include <rd/core/math/vec3.hpp>

// Shared constant from the Windows lightmap module (VA 0x47af10).
extern "C" const volatile float g_math3dUnitAndZero[2] = {1.0f, 0.0f};

namespace rd {

f64 vec3_dot(const Vec3d& a, const Vec3d& b) noexcept { return Vec3d_DotProduct(&a, &b); }
void vec3_cross(const Vec3d& a, const Vec3d& b, Vec3d& out) noexcept {
    Vec3d_CrossProduct(&a, &b, &out);
}
f64 vec3_distance_sq(const Vec3d& a, const Vec3d& b) noexcept { return Vec3d_DistanceSquared(&a, &b); }
f64 vec3_distance(const Vec3d& a, const Vec3d& b) noexcept { return Vec3d_Distance(&a, &b); }
f64 vec3_length(const Vec3d& v) noexcept { return Vec3d_Length(&v); }
void vec3_scale_div(Vec3d& v, f32 scale) noexcept { Vec3d_ScaleDiv(&v, scale); }
void vec3_scale_mul(Vec3d& v, f32 scale) noexcept { Vec3d_ScaleMul(&v, scale); }
void vec3_normalize(Vec3d& v) noexcept { Vec3d_Normalize(&v); }
void vec3_sub(Vec3d& a, const Vec3d& b) noexcept { Vec3d_Subtract(&a, &b); }
const Vec3d& vec3_add(Vec3d& a, const Vec3d& b) noexcept {
    return static_cast<const Vec3d&>(*Vec3d_Add(&a, &b));
}
f64 vec3_normalized_diff_dot(const Vec3d& target, const Vec3d& a, const Vec3d& b) noexcept {
    return Vec3d_NormalizedDiffDot(&target, &a, &b);
}
void vec3_compute_normal(const Vec3d& a, const Vec3d& b, const Vec3d& c, Vec3d& out) noexcept {
    Vec3d_ComputeNormal(&a, &b, &c, &out);
}

} // namespace rd
