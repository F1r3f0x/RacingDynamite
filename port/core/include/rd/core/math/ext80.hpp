#pragma once

#include <cstdint>
#include <type_traits>

namespace rd {

// Portable IEEE-754 binary80 (x87 80-bit extended precision, round-to-nearest-even,
// matching control word 0x037f). Used when RD_USE_SOFT_EXT80 == 1 (default on ARM/non-x86,
// opt-in on x86-64 for deterministic cross-architecture verification).
struct SoftExt80 {
    uint64_t sig = 0;
    uint16_t exp_sign = 0;

    constexpr SoftExt80() noexcept = default;
    constexpr SoftExt80(uint64_t sig_bits, uint16_t exp_sign_bits) noexcept
        : sig(sig_bits), exp_sign(exp_sign_bits) {}

    SoftExt80(double v) noexcept;
    SoftExt80(float v) noexcept;
    SoftExt80(const long double& v) noexcept;
    SoftExt80(bool v) noexcept;
    SoftExt80(char v) noexcept;
    SoftExt80(signed char v) noexcept;
    SoftExt80(unsigned char v) noexcept;
    SoftExt80(short v) noexcept;
    SoftExt80(unsigned short v) noexcept;
    SoftExt80(int v) noexcept;
    SoftExt80(unsigned int v) noexcept;
    SoftExt80(long v) noexcept;
    SoftExt80(unsigned long v) noexcept;
    SoftExt80(long long v) noexcept;
    SoftExt80(unsigned long long v) noexcept;

    operator double() const noexcept;
    explicit operator float() const noexcept;
    explicit operator bool() const noexcept;
    explicit operator char() const noexcept;
    explicit operator signed char() const noexcept;
    explicit operator unsigned char() const noexcept;
    explicit operator short() const noexcept;
    explicit operator unsigned short() const noexcept;
    explicit operator int() const noexcept;
    explicit operator unsigned int() const noexcept;
    explicit operator long() const noexcept;
    explicit operator unsigned long() const noexcept;
    explicit operator long long() const noexcept;
    explicit operator unsigned long long() const noexcept;

    SoftExt80 operator+() const noexcept { return *this; }
    SoftExt80 operator-() const noexcept {
        return SoftExt80{sig, static_cast<uint16_t>(exp_sign ^ 0x8000u)};
    }

    SoftExt80& operator+=(const SoftExt80& rhs) noexcept;
    SoftExt80& operator-=(const SoftExt80& rhs) noexcept;
    SoftExt80& operator*=(const SoftExt80& rhs) noexcept;
    SoftExt80& operator/=(const SoftExt80& rhs) noexcept;

    template <class T, std::enable_if_t<std::is_arithmetic_v<T>, int> = 0>
    SoftExt80& operator+=(T rhs) noexcept { return *this += SoftExt80(rhs); }
    template <class T, std::enable_if_t<std::is_arithmetic_v<T>, int> = 0>
    SoftExt80& operator-=(T rhs) noexcept { return *this -= SoftExt80(rhs); }
    template <class T, std::enable_if_t<std::is_arithmetic_v<T>, int> = 0>
    SoftExt80& operator*=(T rhs) noexcept { return *this *= SoftExt80(rhs); }
    template <class T, std::enable_if_t<std::is_arithmetic_v<T>, int> = 0>
    SoftExt80& operator/=(T rhs) noexcept { return *this /= SoftExt80(rhs); }
};

SoftExt80 ext80_add(SoftExt80 a, SoftExt80 b) noexcept;
SoftExt80 ext80_sub(SoftExt80 a, SoftExt80 b) noexcept;
SoftExt80 ext80_mul(SoftExt80 a, SoftExt80 b) noexcept;
SoftExt80 ext80_div(SoftExt80 a, SoftExt80 b) noexcept;
SoftExt80 ext80_fabs(SoftExt80 a) noexcept;
SoftExt80 ext80_sqrt(SoftExt80 a) noexcept;
SoftExt80 ext80_floor(SoftExt80 a) noexcept;
SoftExt80 ext80_ceil(SoftExt80 a) noexcept;
SoftExt80 ext80_sin(SoftExt80 a) noexcept;
SoftExt80 ext80_cos(SoftExt80 a) noexcept;
SoftExt80 ext80_tan(SoftExt80 a) noexcept;
SoftExt80 ext80_atan(SoftExt80 a) noexcept;
SoftExt80 ext80_atan2(SoftExt80 y, SoftExt80 x) noexcept;
SoftExt80 ext80_asin(SoftExt80 a) noexcept;

bool ext80_eq(SoftExt80 a, SoftExt80 b) noexcept;
bool ext80_lt(SoftExt80 a, SoftExt80 b) noexcept;
bool ext80_le(SoftExt80 a, SoftExt80 b) noexcept;
bool ext80_is_nan(SoftExt80 a) noexcept;
bool ext80_is_inf(SoftExt80 a) noexcept;
bool ext80_is_zero(SoftExt80 a) noexcept;

double ext80_to_double(SoftExt80 a) noexcept;
float ext80_to_float(SoftExt80 a) noexcept;
int64_t ext80_to_i64(SoftExt80 a) noexcept;
uint64_t ext80_to_u64(SoftExt80 a) noexcept;

inline SoftExt80& SoftExt80::operator+=(const SoftExt80& rhs) noexcept {
    *this = ext80_add(*this, rhs);
    return *this;
}
inline SoftExt80& SoftExt80::operator-=(const SoftExt80& rhs) noexcept {
    *this = ext80_sub(*this, rhs);
    return *this;
}
inline SoftExt80& SoftExt80::operator*=(const SoftExt80& rhs) noexcept {
    *this = ext80_mul(*this, rhs);
    return *this;
}
inline SoftExt80& SoftExt80::operator/=(const SoftExt80& rhs) noexcept {
    *this = ext80_div(*this, rhs);
    return *this;
}

inline SoftExt80 operator+(SoftExt80 a, SoftExt80 b) noexcept { return ext80_add(a, b); }
inline SoftExt80 operator-(SoftExt80 a, SoftExt80 b) noexcept { return ext80_sub(a, b); }
inline SoftExt80 operator*(SoftExt80 a, SoftExt80 b) noexcept { return ext80_mul(a, b); }
inline SoftExt80 operator/(SoftExt80 a, SoftExt80 b) noexcept { return ext80_div(a, b); }

inline bool operator==(SoftExt80 a, SoftExt80 b) noexcept { return ext80_eq(a, b); }
inline bool operator!=(SoftExt80 a, SoftExt80 b) noexcept { return !ext80_eq(a, b); }
inline bool operator<(SoftExt80 a, SoftExt80 b) noexcept { return ext80_lt(a, b); }
inline bool operator<=(SoftExt80 a, SoftExt80 b) noexcept { return ext80_le(a, b); }
inline bool operator>(SoftExt80 a, SoftExt80 b) noexcept { return ext80_lt(b, a); }
inline bool operator>=(SoftExt80 a, SoftExt80 b) noexcept { return ext80_le(b, a); }

template <class T, std::enable_if_t<std::is_arithmetic_v<T>, int> = 0>
inline SoftExt80 operator+(SoftExt80 a, T b) noexcept { return ext80_add(a, SoftExt80(b)); }
template <class T, std::enable_if_t<std::is_arithmetic_v<T>, int> = 0>
inline SoftExt80 operator+(T a, SoftExt80 b) noexcept { return ext80_add(SoftExt80(a), b); }
template <class T, std::enable_if_t<std::is_arithmetic_v<T>, int> = 0>
inline SoftExt80 operator-(SoftExt80 a, T b) noexcept { return ext80_sub(a, SoftExt80(b)); }
template <class T, std::enable_if_t<std::is_arithmetic_v<T>, int> = 0>
inline SoftExt80 operator-(T a, SoftExt80 b) noexcept { return ext80_sub(SoftExt80(a), b); }
template <class T, std::enable_if_t<std::is_arithmetic_v<T>, int> = 0>
inline SoftExt80 operator*(SoftExt80 a, T b) noexcept { return ext80_mul(a, SoftExt80(b)); }
template <class T, std::enable_if_t<std::is_arithmetic_v<T>, int> = 0>
inline SoftExt80 operator*(T a, SoftExt80 b) noexcept { return ext80_mul(SoftExt80(a), b); }
template <class T, std::enable_if_t<std::is_arithmetic_v<T>, int> = 0>
inline SoftExt80 operator/(SoftExt80 a, T b) noexcept { return ext80_div(a, SoftExt80(b)); }
template <class T, std::enable_if_t<std::is_arithmetic_v<T>, int> = 0>
inline SoftExt80 operator/(T a, SoftExt80 b) noexcept { return ext80_div(SoftExt80(a), b); }

template <class T, std::enable_if_t<std::is_arithmetic_v<T>, int> = 0>
inline bool operator==(SoftExt80 a, T b) noexcept { return ext80_eq(a, SoftExt80(b)); }
template <class T, std::enable_if_t<std::is_arithmetic_v<T>, int> = 0>
inline bool operator==(T a, SoftExt80 b) noexcept { return ext80_eq(SoftExt80(a), b); }
template <class T, std::enable_if_t<std::is_arithmetic_v<T>, int> = 0>
inline bool operator!=(SoftExt80 a, T b) noexcept { return !ext80_eq(a, SoftExt80(b)); }
template <class T, std::enable_if_t<std::is_arithmetic_v<T>, int> = 0>
inline bool operator!=(T a, SoftExt80 b) noexcept { return !ext80_eq(SoftExt80(a), b); }
template <class T, std::enable_if_t<std::is_arithmetic_v<T>, int> = 0>
inline bool operator<(SoftExt80 a, T b) noexcept { return ext80_lt(a, SoftExt80(b)); }
template <class T, std::enable_if_t<std::is_arithmetic_v<T>, int> = 0>
inline bool operator<(T a, SoftExt80 b) noexcept { return ext80_lt(SoftExt80(a), b); }
template <class T, std::enable_if_t<std::is_arithmetic_v<T>, int> = 0>
inline bool operator<=(SoftExt80 a, T b) noexcept { return ext80_le(a, SoftExt80(b)); }
template <class T, std::enable_if_t<std::is_arithmetic_v<T>, int> = 0>
inline bool operator<=(T a, SoftExt80 b) noexcept { return ext80_le(SoftExt80(a), b); }
template <class T, std::enable_if_t<std::is_arithmetic_v<T>, int> = 0>
inline bool operator>(SoftExt80 a, T b) noexcept { return ext80_lt(SoftExt80(b), a); }
template <class T, std::enable_if_t<std::is_arithmetic_v<T>, int> = 0>
inline bool operator>(T a, SoftExt80 b) noexcept { return ext80_lt(b, SoftExt80(a)); }
template <class T, std::enable_if_t<std::is_arithmetic_v<T>, int> = 0>
inline bool operator>=(SoftExt80 a, T b) noexcept { return ext80_le(SoftExt80(b), a); }
template <class T, std::enable_if_t<std::is_arithmetic_v<T>, int> = 0>
inline bool operator>=(T a, SoftExt80 b) noexcept { return ext80_le(b, SoftExt80(a)); }

// Match x87 promote-operate-store semantics when accumulating extended expressions into double/float.
inline double& operator+=(double& lhs, SoftExt80 rhs) noexcept {
    lhs = ext80_to_double(ext80_add(SoftExt80(lhs), rhs));
    return lhs;
}
inline double& operator-=(double& lhs, SoftExt80 rhs) noexcept {
    lhs = ext80_to_double(ext80_sub(SoftExt80(lhs), rhs));
    return lhs;
}
inline double& operator*=(double& lhs, SoftExt80 rhs) noexcept {
    lhs = ext80_to_double(ext80_mul(SoftExt80(lhs), rhs));
    return lhs;
}
inline double& operator/=(double& lhs, SoftExt80 rhs) noexcept {
    lhs = ext80_to_double(ext80_div(SoftExt80(lhs), rhs));
    return lhs;
}
inline float& operator+=(float& lhs, SoftExt80 rhs) noexcept {
    lhs = ext80_to_float(ext80_add(SoftExt80(lhs), rhs));
    return lhs;
}
inline float& operator-=(float& lhs, SoftExt80 rhs) noexcept {
    lhs = ext80_to_float(ext80_sub(SoftExt80(lhs), rhs));
    return lhs;
}
inline float& operator*=(float& lhs, SoftExt80 rhs) noexcept {
    lhs = ext80_to_float(ext80_mul(SoftExt80(lhs), rhs));
    return lhs;
}
inline float& operator/=(float& lhs, SoftExt80 rhs) noexcept {
    lhs = ext80_to_float(ext80_div(SoftExt80(lhs), rhs));
    return lhs;
}

} // namespace rd
