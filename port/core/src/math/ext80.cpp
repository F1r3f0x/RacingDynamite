#include <rd/core/math/ext80.hpp>

#include <bit>
#include <cfloat>
#include <cstring>

namespace rd {
namespace {

#if defined(__SIZEOF_INT128__) && !defined(RD_FORCE_PORTABLE_U128)
__extension__ using u128 = unsigned __int128;

constexpr u128 make_u128(uint64_t hi, uint64_t lo) noexcept {
    return (static_cast<u128>(hi) << 64) | static_cast<u128>(lo);
}
#else
struct u128 {
    uint64_t lo = 0;
    uint64_t hi = 0;

    constexpr u128() noexcept = default;
    constexpr u128(uint64_t v) noexcept : lo(v), hi(0) {}
    constexpr u128(uint64_t h, uint64_t l) noexcept : lo(l), hi(h) {}

    constexpr explicit operator uint64_t() const noexcept { return lo; }
    constexpr explicit operator bool() const noexcept { return (hi | lo) != 0; }

    friend constexpr bool operator==(u128 a, u128 b) noexcept { return a.hi == b.hi && a.lo == b.lo; }
    friend constexpr bool operator!=(u128 a, u128 b) noexcept { return !(a == b); }
    friend constexpr bool operator<(u128 a, u128 b) noexcept { return a.hi < b.hi || (a.hi == b.hi && a.lo < b.lo); }
    friend constexpr bool operator<=(u128 a, u128 b) noexcept { return !(b < a); }
    friend constexpr bool operator>(u128 a, u128 b) noexcept { return b < a; }
    friend constexpr bool operator>=(u128 a, u128 b) noexcept { return !(a < b); }

    friend constexpr u128 operator+(u128 a, u128 b) noexcept {
        const uint64_t l = a.lo + b.lo;
        const uint64_t c = (l < a.lo) ? 1u : 0u;
        return u128{a.hi + b.hi + c, l};
    }
    friend constexpr u128 operator-(u128 a, u128 b) noexcept {
        const uint64_t l = a.lo - b.lo;
        const uint64_t br = (a.lo < b.lo) ? 1u : 0u;
        return u128{a.hi - b.hi - br, l};
    }
    friend constexpr u128 operator|(u128 a, u128 b) noexcept { return u128{a.hi | b.hi, a.lo | b.lo}; }
    friend constexpr u128 operator&(u128 a, u128 b) noexcept { return u128{a.hi & b.hi, a.lo & b.lo}; }

    friend constexpr u128 operator<<(u128 a, int s) noexcept {
        if (s <= 0) return a;
        if (s >= 128) return u128{0, 0};
        if (s >= 64) return u128{a.lo << (s - 64), 0};
        return u128{(a.hi << s) | (a.lo >> (64 - s)), a.lo << s};
    }
    friend constexpr u128 operator>>(u128 a, int s) noexcept {
        if (s <= 0) return a;
        if (s >= 128) return u128{0, 0};
        if (s >= 64) return u128{0, a.hi >> (s - 64)};
        return u128{a.hi >> s, (a.hi << (64 - s)) | (a.lo >> s)};
    }

    static constexpr u128 mul64(uint64_t a, uint64_t b) noexcept {
        const uint64_t a0 = a & 0xffffffffULL;
        const uint64_t a1 = a >> 32;
        const uint64_t b0 = b & 0xffffffffULL;
        const uint64_t b1 = b >> 32;
        const uint64_t p00 = a0 * b0;
        const uint64_t p01 = a0 * b1;
        const uint64_t p10 = a1 * b0;
        const uint64_t p11 = a1 * b1;
        const uint64_t mid = (p00 >> 32) + (p01 & 0xffffffffULL) + (p10 & 0xffffffffULL);
        const uint64_t hi = p11 + (p01 >> 32) + (p10 >> 32) + (mid >> 32);
        const uint64_t lo = (mid << 32) | (p00 & 0xffffffffULL);
        return u128{hi, lo};
    }

    friend constexpr u128 operator*(u128 a, u128 b) noexcept {
        u128 p = mul64(a.lo, b.lo);
        p.hi += a.hi * b.lo + a.lo * b.hi;
        return p;
    }

    static constexpr void divmod_u64(u128 num, uint64_t den, u128& q_out, uint64_t& r_out) noexcept {
        u128 q{0, 0};
        uint64_t r = 0;
        for (int i = 127; i >= 0; --i) {
            const uint64_t bit = (i >= 64) ? ((num.hi >> (i - 64)) & 1u) : ((num.lo >> i) & 1u);
            const bool overflow = (r >> 63) != 0;
            r = (r << 1) | bit;
            if (overflow || r >= den) {
                r -= den;
                if (i >= 64) q.hi |= (uint64_t{1} << (i - 64));
                else q.lo |= (uint64_t{1} << i);
            }
        }
        q_out = q;
        r_out = r;
    }

    friend constexpr u128 operator/(u128 a, uint64_t den) noexcept {
        u128 q;
        uint64_t r = 0;
        divmod_u64(a, den, q, r);
        return q;
    }
    friend constexpr u128 operator%(u128 a, uint64_t den) noexcept {
        u128 q;
        uint64_t r = 0;
        divmod_u64(a, den, q, r);
        return u128{0, r};
    }

    constexpr u128& operator+=(u128 b) noexcept { *this = *this + b; return *this; }
    constexpr u128& operator-=(u128 b) noexcept { *this = *this - b; return *this; }
    constexpr u128& operator|=(u128 b) noexcept { *this = *this | b; return *this; }
    constexpr u128& operator<<=(int s) noexcept { *this = *this << s; return *this; }
    constexpr u128& operator>>=(int s) noexcept { *this = *this >> s; return *this; }
};

constexpr u128 make_u128(uint64_t hi, uint64_t lo) noexcept {
    return u128{hi, lo};
}
#endif

// Signed Q3.124 fixed-point constants (124 fractional bits -> ~60 guard bits past binary80).
constexpr u128 kQ124_One = make_u128(0x1000000000000000ULL, 0x0000000000000000ULL);
constexpr u128 kQ124_Pi = make_u128(0x3243f6a8885a308dULL, 0x313198a2e0370734ULL);
constexpr u128 kQ124_PiHalf = make_u128(0x1921fb54442d1846ULL, 0x9898cc51701b839aULL);
constexpr u128 kQ124_PiQuarter = make_u128(0x0c90fdaa22168c23ULL, 0x4c4c6628b80dc1cdULL);
constexpr u128 kQ124_Atan_1_4 = make_u128(0x03eb6ebf25901bacULL, 0x55b71e7bd7de8860ULL);
constexpr u128 kQ124_Atan_1_2 = make_u128(0x076b19c1586ed3daULL, 0x2b7f222f65e1d468ULL);
constexpr u128 kQ124_Atan_3_4 = make_u128(0x0a4bc7d1934f7092ULL, 0x419a87f2a457dacaULL);
constexpr u128 kQ124_Atan_1 = kQ124_PiQuarter;

constexpr uint16_t kSignMask = 0x8000u;
constexpr uint16_t kExpMask = 0x7fffu;
constexpr int32_t kExpMax = 0x7fff;
constexpr int32_t kExpBias = 16383;
constexpr uint64_t kIntBit = uint64_t{1} << 63;

constexpr SoftExt80 kZero{0, 0};
constexpr SoftExt80 kOne{kIntBit, 0x3fffu};
constexpr SoftExt80 kHalf{kIntBit, 0x3ffeu};
constexpr SoftExt80 kQNaN{0xc000000000000000ULL, 0xffffu}; // x87 real indefinite

// Exact binary80 constants computed to 100 decimal digits.
constexpr SoftExt80 kPi{0xc90fdaa22168c235ULL, 0x4000u};
constexpr SoftExt80 kPiHalf{0xc90fdaa22168c235ULL, 0x3fffu};
constexpr SoftExt80 kPiQuarter{0xc90fdaa22168c235ULL, 0x3ffeu};

// Intel x87 hardware internal 66-bit approximation of pi/2 used by fsin/fcos/fptan:
// (0xc90fdaa22168c234 * 4 + 3) * 2^-65.
constexpr u128 kX87PiHalf66 = (static_cast<u128>(0xc90fdaa22168c234ULL) << 2) | 3u;

inline bool sign_of(SoftExt80 a) noexcept { return (a.exp_sign & kSignMask) != 0; }
inline int32_t raw_exp(SoftExt80 a) noexcept { return static_cast<int32_t>(a.exp_sign & kExpMask); }
inline SoftExt80 make_raw(bool sign, int32_t exp, uint64_t sig) noexcept {
    return SoftExt80{sig, static_cast<uint16_t>((sign ? kSignMask : 0u) | static_cast<uint16_t>(exp & kExpMask))};
}
inline SoftExt80 make_zero(bool sign) noexcept { return make_raw(sign, 0, 0); }
inline SoftExt80 make_inf(bool sign) noexcept { return make_raw(sign, kExpMax, kIntBit); }
inline int clz64(uint64_t v) noexcept { return v ? __builtin_clzll(v) : 64; }

// Unpack a finite non-zero binary80 (handles subnormals and unnormals safely).
struct Unpacked {
    bool sign;
    int32_t exp; // unbiased; value = (-1)^sign * (sig / 2^63) * 2^exp
    uint64_t sig;
};

inline Unpacked unpack_nonzero(SoftExt80 a) noexcept {
    const bool s = sign_of(a);
    int32_t e = raw_exp(a);
    uint64_t m = a.sig;
    if (e == 0) {
        if (m == 0) return {s, 0, 0};
        const int shift = clz64(m);
        m <<= shift;
        e = 1 - kExpBias - shift;
    } else {
        e -= kExpBias;
        if ((m & kIntBit) == 0) {
            if (m == 0) return {s, 0, 0};
            const int shift = clz64(m);
            m <<= shift;
            e -= shift;
        }
    }
    return {s, e, m};
}

// Round a 64-bit significand + 64-bit fractional remainder to binary80 (round-to-nearest-even).
inline SoftExt80 round_pack(bool sign, int32_t exp, uint64_t sig, uint64_t rem) noexcept {
    if (sig == 0 && rem == 0) return make_zero(sign);

    // Normalize left if integer bit is clear.
    while ((sig & kIntBit) == 0) {
        sig = (sig << 1) | (rem >> 63);
        rem <<= 1;
        --exp;
    }

    int32_t biased = exp + kExpBias;
    if (biased >= kExpMax) return make_inf(sign);

    if (biased <= 0) {
        // Subnormal: shift right by (1 - biased).
        const int32_t shift = 1 - biased;
        if (shift > 64) {
            // Strictly smaller than half of smallest subnormal -> zero.
            return make_zero(sign);
        }
        if (shift == 64) {
            const uint64_t sticky = (sig & ((uint64_t{1} << 63) - 1)) | rem;
            const bool round_up = (sig & kIntBit) && sticky != 0;
            return make_raw(sign, 0, round_up ? 1u : 0u);
        }
        const uint64_t lost = sig << (64 - shift);
        const uint64_t sticky = (rem != 0) ? 1u : 0u;
        sig >>= shift;
        rem = lost | sticky;
        biased = 0;
    }

    const uint64_t half = uint64_t{1} << 63;
    const bool round_up = (rem > half) || (rem == half && (sig & 1u) != 0);
    if (round_up) {
        if (++sig == 0) {
            sig = kIntBit;
            if (++biased >= kExpMax) return make_inf(sign);
        } else if (biased == 0 && (sig & kIntBit) != 0) {
            biased = 1;
        }
    }
    if (sig == 0) return make_zero(sign);
    return make_raw(sign, biased, sig);
}

inline void shr_jam(uint64_t& hi, uint64_t& lo, int32_t shift) noexcept {
    if (shift <= 0) return;
    if (shift < 64) {
        const uint64_t sticky = (lo << (64 - shift)) != 0 ? 1u : 0u;
        lo = (hi << (64 - shift)) | (lo >> shift) | sticky;
        hi >>= shift;
    } else if (shift == 64) {
        const uint64_t sticky = lo != 0 ? 1u : 0u;
        lo = hi | sticky;
        hi = 0;
    } else if (shift < 128) {
        const int32_t s = shift - 64;
        const uint64_t sticky = ((hi << (64 - s)) | lo) != 0 ? 1u : 0u;
        lo = (hi >> s) | sticky;
        hi = 0;
    } else {
        lo = (hi | lo) != 0 ? 1u : 0u;
        hi = 0;
    }
}

inline SoftExt80 add_mags(bool sign, SoftExt80 a, SoftExt80 b) noexcept {
    const Unpacked ua = unpack_nonzero(a);
    const Unpacked ub = unpack_nonzero(b);
    Unpacked hi_u = ua, lo_u = ub;
    if (hi_u.exp < lo_u.exp || (hi_u.exp == lo_u.exp && hi_u.sig < lo_u.sig)) {
        hi_u = ub;
        lo_u = ua;
    }
    const int32_t diff = hi_u.exp - lo_u.exp;
    uint64_t lo_hi = lo_u.sig;
    uint64_t lo_lo = 0;
    shr_jam(lo_hi, lo_lo, diff);
    uint64_t sum_lo = lo_lo;
    u128 sum = static_cast<u128>(hi_u.sig) + static_cast<u128>(lo_hi);
    uint64_t sum_hi = static_cast<uint64_t>(sum);
    int32_t exp = hi_u.exp;
    if (sum >> 64) {
        const uint64_t sticky = (sum_lo != 0) ? 1u : 0u;
        sum_lo = (sum_hi << 63) | (sum_lo >> 1) | sticky;
        sum_hi = (uint64_t{1} << 63) | (sum_hi >> 1);
        ++exp;
    }
    return round_pack(sign, exp, sum_hi, sum_lo);
}

inline SoftExt80 sub_mags(SoftExt80 a, SoftExt80 b) noexcept {
    const Unpacked ua = unpack_nonzero(a);
    const Unpacked ub = unpack_nonzero(b);
    Unpacked hi_u = ua, lo_u = ub;
    if (hi_u.exp < lo_u.exp || (hi_u.exp == lo_u.exp && hi_u.sig < lo_u.sig)) {
        hi_u = ub;
        lo_u = ua;
    }
    if (hi_u.exp == lo_u.exp && hi_u.sig == lo_u.sig) {
        return make_zero(false);
    }
    const int32_t diff = hi_u.exp - lo_u.exp;
    uint64_t lo_hi = lo_u.sig;
    uint64_t lo_lo = 0;
    shr_jam(lo_hi, lo_lo, diff);
    uint64_t res_lo = uint64_t{0} - lo_lo;
    uint64_t borrow = (lo_lo != 0) ? 1u : 0u;
    uint64_t res_hi = hi_u.sig - lo_hi - borrow;
    return round_pack(hi_u.sign, hi_u.exp, res_hi, res_lo);
}

inline SoftExt80 from_u64_sign(bool sign, uint64_t v) noexcept {
    if (v == 0) return make_zero(sign);
    const int shift = clz64(v);
    return make_raw(sign, kExpBias + (63 - shift), v << shift);
}

// Compute 128-bit integer square root: returns floor(sqrt(n)) for n <= 2^126 (fits in 64 bits).
inline uint64_t isqrt128(u128 n, bool& exact) noexcept {
    // 64-bit restoring/bit-by-bit root is branch-predictable, exact, and UB-free.
    u128 rem = 0;
    uint64_t root = 0;
    for (int i = 63; i >= 0; --i) {
        const u128 pair = (n >> (i * 2)) & 3u;
        rem = (rem << 2) | pair;
        const u128 cand = (static_cast<u128>(root) << 2) | 1u;
        root <<= 1;
        if (rem >= cand) {
            rem -= cand;
            root |= 1u;
        }
    }
    exact = (rem == 0);
    return root;
}

// Exact range reduction for |x| < 2^60 using Intel's 66-bit pi/2 constant,
// keeping the reduced angle r in full unrounded Q3.124 (124 fractional bits).
struct ReducedAngle {
    int64_t k = 0;
    u128 rq = 0;
    bool r_neg = false;
    SoftExt80 r_small = kZero;
    bool is_tiny = false;
    bool is_zero = false;
};

// Exact unsigned Q3.124 helpers (124 fractional bits; magnitudes < 8 fit in u128).
inline u128 mul_u128_q124(u128 a, u128 b) noexcept {
    const uint64_t a0 = static_cast<uint64_t>(a);
    const uint64_t a1 = static_cast<uint64_t>(a >> 64);
    const uint64_t b0 = static_cast<uint64_t>(b);
    const uint64_t b1 = static_cast<uint64_t>(b >> 64);
    const u128 p00 = static_cast<u128>(a0) * b0;
    const u128 p01 = static_cast<u128>(a0) * b1;
    const u128 p10 = static_cast<u128>(a1) * b0;
    const u128 p11 = static_cast<u128>(a1) * b1;
    const u128 mid = (p00 >> 64) + static_cast<uint64_t>(p01) + static_cast<uint64_t>(p10);
    const u128 hi = p11 + (p01 >> 64) + (p10 >> 64) + (mid >> 64);
    const uint64_t w1 = static_cast<uint64_t>(mid);
    const uint64_t w0 = static_cast<uint64_t>(p00);
    // Product is (hi:w1:w0) with 248 fractional bits -> shift right 124 with round-to-nearest.
    const u128 out = (hi << 4) | (static_cast<u128>(w1) >> 60);
    const uint64_t round_bit = (w1 >> 59) & 1u;
    const bool sticky = ((w1 & ((uint64_t{1} << 59) - 1)) | w0) != 0;
    return out + ((round_bit && (sticky || (out & 1u))) ? 1u : 0u);
}

inline u128 div_frac_q124(u128 num, u128 den) noexcept {
    // Precondition: num <= den (returns round(num * 2^124 / den)).
    if (num == den) return kQ124_One;
    u128 q = 0;
    u128 r = num;
    for (int i = 123; i >= 0; --i) {
        const bool hi_bit = (r >> 127) != 0;
        r <<= 1;
        if (hi_bit || r >= den) {
            r -= den;
            q |= (u128{1} << i);
        }
    }
    const bool hi_bit = (r >> 127) != 0;
    const u128 r2 = r << 1;
    const bool round_up = hi_bit || r2 > den || (r2 == den && (q & 1u));
    return q + (round_up ? 1u : 0u);
}

inline u128 div_small_u128(u128 num, uint64_t den) noexcept {
    // Exact round(num / den) for small positive integer den.
    const u128 q = num / den;
    const u128 r = num % den;
    const u128 r2 = r << 1;
    return q + ((r2 > den || (r2 == den && (q & 1u))) ? 1u : 0u);
}

// Convert binary80 |x| < 8 to unsigned Q3.124 (exact for all exp >= -124).
inline u128 ext80_mag_to_q124(SoftExt80 x) noexcept {
    if (ext80_is_zero(x)) return 0;
    const Unpacked u = unpack_nonzero(x);
    // value = u.sig * 2^(u.exp - 63); in Q3.124 scale by 2^124 -> shift left by u.exp + 61.
    const int32_t sh = u.exp + 61;
    if (sh >= 0) {
        return (sh < 64) ? (static_cast<u128>(u.sig) << sh) : 0;
    }
    const int32_t rsh = -sh;
    if (rsh > 64) return 0;
    if (rsh == 64) {
        const uint64_t half = uint64_t{1} << 63;
        return (u.sig > half) ? 1u : 0u;
    }
    const uint64_t out = u.sig >> rsh;
    const uint64_t rem = u.sig << (64 - rsh);
    const uint64_t half = uint64_t{1} << 63;
    return out + ((rem > half || (rem == half && (out & 1u))) ? 1u : 0u);
}

inline SoftExt80 q124_to_ext80(bool sign, u128 q) noexcept {
    if (q == 0) return make_zero(sign);
    const uint64_t hi = static_cast<uint64_t>(q >> 64);
    const uint64_t lo = static_cast<uint64_t>(q);
    const int32_t top_bit = hi ? (64 + (63 - clz64(hi))) : (63 - clz64(lo));
    const int32_t exp = top_bit - 124;
    uint64_t sig = 0;
    uint64_t rem = 0;
    const int32_t sh = top_bit - 63;
    if (sh == 0) {
        sig = lo;
    } else if (sh < 0) {
        sig = lo << (-sh);
    } else if (sh < 64) {
        sig = (hi << (64 - sh)) | (lo >> sh);
        rem = lo << (64 - sh);
    } else {
        sig = hi;
        rem = lo;
    }
    return round_pack(sign, exp, sig, rem);
}

inline ReducedAngle reduce_trig_arg(SoftExt80 a) noexcept {
    ReducedAngle out;
    const Unpacked u = unpack_nonzero(a);
    if (ext80_le(ext80_fabs(a), SoftExt80(1.25))) {
        out.k = 0;
        out.r_neg = u.sign;
        out.r_small = a;
        if (u.exp < -35) {
            out.is_tiny = true;
        } else {
            out.rq = ext80_mag_to_q124(a);
        }
        return out;
    }

    constexpr SoftExt80 kTwoOverPi{0xa2f9836e4e44152aULL, 0x3ffeu};
    const SoftExt80 q_ext = ext80_mul(ext80_fabs(a), kTwoOverPi);
    int64_t k_mag = 0;
    if (ext80_lt(q_ext, kHalf)) {
        k_mag = 0;
    } else {
        const SoftExt80 q_plus = ext80_add(q_ext, kHalf);
        const SoftExt80 q_floor = ext80_floor(q_plus);
        k_mag = ext80_to_i64(q_floor);
        const SoftExt80 frac = ext80_sub(q_ext, ext80_floor(q_ext));
        if (ext80_eq(frac, kHalf) && (k_mag & 1)) {
            --k_mag;
        }
    }
    if (k_mag == 0) {
        out.k = 0;
        out.r_neg = u.sign;
        out.r_small = a;
        if (u.exp < -35) {
            out.is_tiny = true;
        } else {
            out.rq = ext80_mag_to_q124(a);
        }
        return out;
    }

    // Represent both |x| and k_mag * pi_half_x87 exactly at bit weight 2^min_lsb.
    const u128 prod = static_cast<u128>(static_cast<uint64_t>(k_mag)) * kX87PiHalf66;
    const int32_t exp_x_lsb = u.exp - 63;
    const int32_t exp_p_lsb = -65;

    auto sub192 = [](uint64_t a0, uint64_t a1, uint64_t a2,
                     uint64_t b0, uint64_t b1, uint64_t b2,
                     uint64_t& r0, uint64_t& r1, uint64_t& r2) noexcept {
        u128 d0 = static_cast<u128>(a0) - b0;
        r0 = static_cast<uint64_t>(d0);
        uint64_t br0 = static_cast<uint64_t>((d0 >> 64) & 1u);
        u128 d1 = static_cast<u128>(a1) - b1 - br0;
        r1 = static_cast<uint64_t>(d1);
        uint64_t br1 = static_cast<uint64_t>((d1 >> 64) & 1u);
        r2 = a2 - b2 - br1;
    };
    auto shl192 = [](uint64_t& v0, uint64_t& v1, uint64_t& v2, int32_t s) noexcept {
        if (s <= 0) return;
        if (s >= 192) { v0 = v1 = v2 = 0; return; }
        while (s >= 64) { v2 = v1; v1 = v0; v0 = 0; s -= 64; }
        if (s > 0) {
            v2 = (v2 << s) | (v1 >> (64 - s));
            v1 = (v1 << s) | (v0 >> (64 - s));
            v0 <<= s;
        }
    };

    const int32_t min_lsb = (exp_x_lsb < exp_p_lsb) ? exp_x_lsb : exp_p_lsb;
    uint64_t x0 = u.sig, x1 = 0, x2 = 0;
    shl192(x0, x1, x2, exp_x_lsb - min_lsb);

    uint64_t p0 = static_cast<uint64_t>(prod);
    uint64_t p1 = static_cast<uint64_t>(prod >> 64);
    uint64_t p2 = 0;
    shl192(p0, p1, p2, exp_p_lsb - min_lsb);

    const bool x_ge_p = (x2 > p2) || (x2 == p2 && (x1 > p1 || (x1 == p1 && x0 >= p0)));
    uint64_t r0 = 0, r1 = 0, r2 = 0;
    bool r_neg = false;
    if (x_ge_p) {
        sub192(x0, x1, x2, p0, p1, p2, r0, r1, r2);
        r_neg = u.sign;
    } else {
        sub192(p0, p1, p2, x0, x1, x2, r0, r1, r2);
        r_neg = !u.sign;
    }

    out.k = u.sign ? -k_mag : k_mag;
    out.r_neg = r_neg;

    int32_t top_bit = -1;
    if (r2) top_bit = 128 + (63 - clz64(r2));
    else if (r1) top_bit = 64 + (63 - clz64(r1));
    else if (r0) top_bit = 63 - clz64(r0);
    if (top_bit < 0) {
        out.is_zero = true;
        out.r_neg = u.sign;
        out.r_small = make_zero(u.sign);
        return out;
    }

    const int32_t exp = min_lsb + top_bit;
    if (exp < -35) {
        uint64_t sig = 0;
        uint64_t rem = 0;
        const int32_t sh = top_bit - 63;
        if (sh == 0) {
            sig = r0;
        } else if (sh < 0) {
            sig = r0 << (-sh);
        } else if (sh < 64) {
            sig = (r1 << (64 - sh)) | (r0 >> sh);
            rem = r0 << (64 - sh);
        } else if (sh == 64) {
            sig = r1;
            rem = r0;
        } else if (sh < 128) {
            const int32_t s = sh - 64;
            sig = (r2 << (64 - s)) | (r1 >> s);
            const uint64_t sticky = r0 != 0 ? 1u : 0u;
            rem = (r1 << (64 - s)) | sticky;
        } else {
            sig = r2;
            rem = r1 | (r0 != 0 ? 1u : 0u);
        }
        out.is_tiny = true;
        out.r_small = round_pack(r_neg, exp, sig, rem);
        return out;
    }

    // Convert 192-bit (r2:r1:r0) with LSB weight 2^min_lsb directly to Q3.124 without 64-bit rounding.
    const int32_t q_sh = min_lsb + 124;
    if (q_sh >= 0) {
        const u128 raw = (static_cast<u128>(r1) << 64) | static_cast<u128>(r0);
        out.rq = (q_sh < 128) ? (raw << q_sh) : 0;
    } else {
        const int32_t rsh = -q_sh;
        const u128 raw = (static_cast<u128>(r1) << 64) | static_cast<u128>(r0);
        if (rsh < 64) {
            const u128 val = (static_cast<u128>(r2) << (128 - rsh)) | (raw >> rsh);
            const uint64_t round_bit = (r0 >> (rsh - 1)) & 1u;
            const bool sticky = (rsh > 1) && ((r0 & ((uint64_t{1} << (rsh - 1)) - 1)) != 0);
            out.rq = val + ((round_bit && (sticky || (val & 1u))) ? 1u : 0u);
        } else if (rsh == 64) {
            const u128 val = (static_cast<u128>(r2) << 64) | r1;
            const uint64_t round_bit = (r0 >> 63) & 1u;
            const bool sticky = (r0 & ((uint64_t{1} << 63) - 1)) != 0;
            out.rq = val + ((round_bit && (sticky || (val & 1u))) ? 1u : 0u);
        } else if (rsh < 128) {
            const int32_t s = rsh - 64;
            const u128 val = (static_cast<u128>(r2) << (64 - s)) | (r1 >> s);
            const uint64_t round_bit = (r1 >> (s - 1)) & 1u;
            const bool sticky = (r0 != 0) || ((s > 1) && ((r1 & ((uint64_t{1} << (s - 1)) - 1)) != 0));
            out.rq = val + ((round_bit && (sticky || (val & 1u))) ? 1u : 0u);
        } else {
            out.rq = 0;
        }
    }
    return out;
}

inline u128 eval_sin_q124(u128 rq) noexcept {
    const u128 r2 = mul_u128_q124(rq, rq);
    // Degree-37 Taylor polynomial on |r| <= 1.25 in Q3.124 (124 fractional bits).
    u128 acc = kQ124_One;
    for (int k = 19; k >= 1; --k) {
        const uint64_t d = static_cast<uint64_t>(2 * k) * static_cast<uint64_t>(2 * k + 1);
        acc = kQ124_One - div_small_u128(mul_u128_q124(r2, acc), d);
    }
    return mul_u128_q124(rq, acc);
}

inline u128 eval_cos_q124(u128 rq) noexcept {
    const u128 r2 = mul_u128_q124(rq, rq);
    u128 acc = kQ124_One;
    for (int k = 19; k >= 1; --k) {
        const uint64_t d = static_cast<uint64_t>(2 * k - 1) * static_cast<uint64_t>(2 * k);
        acc = kQ124_One - div_small_u128(mul_u128_q124(r2, acc), d);
    }
    return acc;
}

inline SoftExt80 div_q124_to_ext80(bool sign, u128 num, u128 den) noexcept {
    if (num == 0) return make_zero(sign);
    if (den == 0) return make_inf(sign);
    auto top_bit_u128 = [](u128 v) noexcept -> int32_t {
        const uint64_t hi = static_cast<uint64_t>(v >> 64);
        return hi ? (64 + (63 - clz64(hi))) : (63 - clz64(static_cast<uint64_t>(v)));
    };
    const int32_t top_num = top_bit_u128(num);
    const int32_t top_den = top_bit_u128(den);
    int32_t exp = top_num - top_den;
    // Scale both operands so their MSB lands at bit 126 (keeping r < 2^127 after subtract).
    u128 n = (top_num <= 126) ? (num << (126 - top_num)) : (num >> (top_num - 126));
    const u128 d = (top_den <= 126) ? (den << (126 - top_den)) : (den >> (top_den - 126));
    if (n < d) {
        n <<= 1;
        --exp;
    }
    uint64_t q = 0;
    u128 r = n;
    for (int i = 63; i >= 0; --i) {
        if (r >= d) {
            r -= d;
            q |= (uint64_t{1} << i);
        }
        r <<= 1;
    }
    uint64_t rem = 0;
    if (r >= d) {
        r -= d;
        rem |= (uint64_t{1} << 63);
    }
    if (r != 0) {
        rem |= 1u;
    }
    return round_pack(sign, exp, q, rem);
}

inline SoftExt80 sin_of_reduced(const ReducedAngle& ra) noexcept {
    if (ra.is_zero) return make_zero(ra.r_neg);
    if (ra.is_tiny) return ra.r_small;
    return q124_to_ext80(ra.r_neg, eval_sin_q124(ra.rq));
}

inline SoftExt80 cos_of_reduced(const ReducedAngle& ra) noexcept {
    if (ra.is_zero || ra.is_tiny) return kOne;
    return q124_to_ext80(false, eval_cos_q124(ra.rq));
}

inline u128 eval_atan_small_q124(u128 u) noexcept {
    // 0 <= u <= 0.13 in Q3.124 -> degree-31 alternating series gives ~124 exact bits!
    if (u == 0) return 0;
    const u128 u2 = mul_u128_q124(u, u);
    u128 acc = div_small_u128(kQ124_One, 41u);
    for (int k = 19; k >= 0; --k) {
        const u128 term = div_small_u128(kQ124_One, static_cast<uint64_t>(2 * k + 1));
        acc = term - mul_u128_q124(u2, acc);
    }
    return mul_u128_q124(u, acc);
}

inline u128 atan_frac_q124(u128 x) noexcept {
    // Precondition: 0 <= x <= 1 in Q3.124. Returns atan(x) in Q3.124.
    constexpr u128 k1_8 = kQ124_One >> 3;
    constexpr u128 k1_4 = kQ124_One >> 2;
    constexpr u128 k3_8 = (kQ124_One * 3) >> 3;
    constexpr u128 k1_2 = kQ124_One >> 1;
    constexpr u128 k5_8 = (kQ124_One * 5) >> 3;
    constexpr u128 k3_4 = (kQ124_One * 3) >> 2;
    constexpr u128 k7_8 = (kQ124_One * 7) >> 3;
    u128 base = 0, c = 0;
    if (x <= k1_8)      { base = 0;              c = 0; }
    else if (x <= k3_8) { base = kQ124_Atan_1_4; c = k1_4; }
    else if (x <= k5_8) { base = kQ124_Atan_1_2; c = k1_2; }
    else if (x <= k7_8) { base = kQ124_Atan_3_4; c = k3_4; }
    else                { base = kQ124_Atan_1;   c = kQ124_One; }
    if (c == 0) return eval_atan_small_q124(x);
    const bool neg = (x < c);
    const u128 num = neg ? (c - x) : (x - c);
    const u128 den = kQ124_One + mul_u128_q124(c, x);
    const u128 u = div_frac_q124(num, den);
    const u128 du = eval_atan_small_q124(u);
    return neg ? (base - du) : (base + du);
}

inline SoftExt80 atan2_q124_pos(bool sy, bool sx, u128 ay, u128 ax) noexcept {
    // The larger input is nonzero. Scaling may round the smaller one to zero.
    const bool y_gt_x = (ay > ax);
    const u128 ratio = y_gt_x ? div_frac_q124(ax, ay) : div_frac_q124(ay, ax);
    u128 ang = atan_frac_q124(ratio);
    if (y_gt_x) ang = kQ124_PiHalf - ang;
    if (sx) ang = kQ124_Pi - ang;
    return q124_to_ext80(sy, ang);
}

} // namespace

// --- Constructors & conversions ---

SoftExt80::SoftExt80(double v) noexcept {
    const uint64_t bits = std::bit_cast<uint64_t>(v);
    const bool sign = (bits >> 63) != 0;
    const int32_t exp = static_cast<int32_t>((bits >> 52) & 0x7ffu);
    const uint64_t frac = bits & ((uint64_t{1} << 52) - 1);
    if (exp == 0) {
        if (frac == 0) {
            *this = make_zero(sign);
        } else {
            const int shift = clz64(frac);
            const uint64_t sig_n = frac << shift;
            // Subnormal double has implicit exp -1022, frac bit 51 is at 2^-1023 -> shift - 11.
            *this = make_raw(sign, kExpBias - 1022 - (shift - 11), sig_n);
        }
    } else if (exp == 0x7ff) {
        if (frac == 0) *this = make_inf(sign);
        else *this = make_raw(sign, kExpMax, kIntBit | (uint64_t{1} << 62) | (frac << 11));
    } else {
        *this = make_raw(sign, exp - 1023 + kExpBias, kIntBit | (frac << 11));
    }
}

SoftExt80::SoftExt80(float v) noexcept {
    const uint32_t bits = std::bit_cast<uint32_t>(v);
    const bool sign = (bits >> 31) != 0;
    const int32_t exp = static_cast<int32_t>((bits >> 23) & 0xffu);
    const uint32_t frac = bits & ((uint32_t{1} << 23) - 1);
    if (exp == 0) {
        if (frac == 0) {
            *this = make_zero(sign);
        } else {
            const uint64_t f64 = static_cast<uint64_t>(frac);
            const int shift = clz64(f64);
            *this = make_raw(sign, kExpBias - 126 - (shift - 40), f64 << shift);
        }
    } else if (exp == 0xff) {
        if (frac == 0) *this = make_inf(sign);
        else *this = make_raw(sign, kExpMax, kIntBit | (uint64_t{1} << 62) | (static_cast<uint64_t>(frac) << 40));
    } else {
        *this = make_raw(sign, exp - 127 + kExpBias, kIntBit | (static_cast<uint64_t>(frac) << 40));
    }
}

// Passing by reference lets even instrumented x86 builds copy the binary80
// representation without a load/store through the x87 register stack.
SoftExt80::SoftExt80(const long double& v) noexcept {
#if (defined(__i386__) || defined(__x86_64__)) && LDBL_MANT_DIG == 64
    std::memcpy(&sig, &v, 8);
    std::memcpy(&exp_sign, reinterpret_cast<const char*>(&v) + 8, 2);
#else
    // On ARM64 (IEEE binary128) or Windows (64-bit long double), fall back through double
    // since port/ code uses SoftExt80/rd_ext80_t directly rather than raw long double.
    *this = SoftExt80(static_cast<double>(v));
#endif
}

SoftExt80::SoftExt80(bool v) noexcept : SoftExt80(v ? kOne : kZero) {}
SoftExt80::SoftExt80(char v) noexcept : SoftExt80(static_cast<long long>(v)) {}
SoftExt80::SoftExt80(signed char v) noexcept : SoftExt80(static_cast<long long>(v)) {}
SoftExt80::SoftExt80(unsigned char v) noexcept : SoftExt80(static_cast<unsigned long long>(v)) {}
SoftExt80::SoftExt80(short v) noexcept : SoftExt80(static_cast<long long>(v)) {}
SoftExt80::SoftExt80(unsigned short v) noexcept : SoftExt80(static_cast<unsigned long long>(v)) {}
SoftExt80::SoftExt80(int v) noexcept : SoftExt80(static_cast<long long>(v)) {}
SoftExt80::SoftExt80(unsigned int v) noexcept : SoftExt80(static_cast<unsigned long long>(v)) {}
SoftExt80::SoftExt80(long v) noexcept : SoftExt80(static_cast<long long>(v)) {}
SoftExt80::SoftExt80(unsigned long v) noexcept : SoftExt80(static_cast<unsigned long long>(v)) {}
SoftExt80::SoftExt80(long long v) noexcept {
    if (v < 0) {
        const uint64_t mag = uint64_t{0} - static_cast<uint64_t>(v);
        *this = from_u64_sign(true, mag);
    } else {
        *this = from_u64_sign(false, static_cast<uint64_t>(v));
    }
}
SoftExt80::SoftExt80(unsigned long long v) noexcept {
    *this = from_u64_sign(false, static_cast<uint64_t>(v));
}

double ext80_to_double(SoftExt80 a) noexcept {
    const bool sign = sign_of(a);
    const uint64_t sbit = sign ? (uint64_t{1} << 63) : 0u;
    if (ext80_is_nan(a)) {
        const uint64_t payload = (a.sig >> 11) & ((uint64_t{1} << 52) - 1);
        return std::bit_cast<double>(sbit | (uint64_t{0x7ff} << 52) | (uint64_t{1} << 51) | payload);
    }
    if (ext80_is_inf(a)) return std::bit_cast<double>(sbit | (uint64_t{0x7ff} << 52));
    if (ext80_is_zero(a)) return std::bit_cast<double>(sbit);

    const Unpacked u = unpack_nonzero(a);
    int32_t d_exp = u.exp + 1023;
    if (d_exp >= 0x7ff) return std::bit_cast<double>(sbit | (uint64_t{0x7ff} << 52));

    uint64_t sig = u.sig;
    if (d_exp <= 0) {
        const int32_t shift = 1 - d_exp;
        if (shift > 64) return std::bit_cast<double>(sbit);
        uint64_t hi = sig, lo = 0;
        shr_jam(hi, lo, shift);
        const uint64_t frac = hi >> 11;
        const uint64_t rem = (hi << 53) | (lo != 0 ? 1u : 0u);
        const uint64_t half = uint64_t{1} << 63;
        uint64_t out_frac = frac + ((rem > half || (rem == half && (frac & 1u) != 0)) ? 1u : 0u);
        return std::bit_cast<double>(sbit | out_frac);
    }

    uint64_t frac = (sig >> 11) & ((uint64_t{1} << 52) - 1);
    const uint64_t rem = sig & ((uint64_t{1} << 11) - 1);
    const uint64_t half = uint64_t{1} << 10;
    if (rem > half || (rem == half && (frac & 1u) != 0)) {
        if (++frac == (uint64_t{1} << 52)) {
            frac = 0;
            if (++d_exp >= 0x7ff) return std::bit_cast<double>(sbit | (uint64_t{0x7ff} << 52));
        }
    }
    return std::bit_cast<double>(sbit | (static_cast<uint64_t>(d_exp) << 52) | frac);
}

float ext80_to_float(SoftExt80 a) noexcept {
    const bool sign = sign_of(a);
    const uint32_t sbit = sign ? (uint32_t{1} << 31) : 0u;
    if (ext80_is_nan(a)) {
        const uint32_t payload = static_cast<uint32_t>((a.sig >> 40) & ((uint64_t{1} << 23) - 1));
        return std::bit_cast<float>(sbit | (uint32_t{0xff} << 23) | (uint32_t{1} << 22) | payload);
    }
    if (ext80_is_inf(a)) return std::bit_cast<float>(sbit | (uint32_t{0xff} << 23));
    if (ext80_is_zero(a)) return std::bit_cast<float>(sbit);

    const Unpacked u = unpack_nonzero(a);
    int32_t f_exp = u.exp + 127;
    if (f_exp >= 0xff) return std::bit_cast<float>(sbit | (uint32_t{0xff} << 23));

    uint64_t sig = u.sig;
    if (f_exp <= 0) {
        const int32_t shift = 1 - f_exp;
        if (shift > 64) return std::bit_cast<float>(sbit);
        uint64_t hi = sig, lo = 0;
        shr_jam(hi, lo, shift);
        const uint32_t frac = static_cast<uint32_t>(hi >> 40);
        const uint64_t rem = (hi << 24) | (lo != 0 ? 1u : 0u);
        const uint64_t half = uint64_t{1} << 63;
        const uint32_t out_frac = frac + ((rem > half || (rem == half && (frac & 1u) != 0)) ? 1u : 0u);
        return std::bit_cast<float>(sbit | out_frac);
    }

    uint32_t frac = static_cast<uint32_t>((sig >> 40) & ((uint64_t{1} << 23) - 1));
    const uint64_t rem = sig & ((uint64_t{1} << 40) - 1);
    const uint64_t half = uint64_t{1} << 39;
    if (rem > half || (rem == half && (frac & 1u) != 0)) {
        if (++frac == (uint32_t{1} << 23)) {
            frac = 0;
            if (++f_exp >= 0xff) return std::bit_cast<float>(sbit | (uint32_t{0xff} << 23));
        }
    }
    return std::bit_cast<float>(sbit | (static_cast<uint32_t>(f_exp) << 23) | frac);
}

int64_t ext80_to_i64(SoftExt80 a) noexcept {
    if (ext80_is_nan(a) || ext80_is_zero(a)) return 0;
    if (ext80_is_inf(a)) return sign_of(a) ? INT64_MIN : INT64_MAX;
    const Unpacked u = unpack_nonzero(a);
    if (u.exp < 0) return 0;
    if (u.exp >= 63) {
        return u.sign ? INT64_MIN : INT64_MAX;
    }
    const uint64_t mag = u.sig >> (63 - u.exp);
    return u.sign ? static_cast<int64_t>(uint64_t{0} - mag) : static_cast<int64_t>(mag);
}

uint64_t ext80_to_u64(SoftExt80 a) noexcept {
    if (ext80_is_nan(a) || ext80_is_zero(a)) return 0;
    if (ext80_is_inf(a)) return sign_of(a) ? 0 : UINT64_MAX;
    const Unpacked u = unpack_nonzero(a);
    if (u.exp < 0) return 0;
    if (u.sign) {
        // Match x86/ARM truncation for negative values small enough for signed range.
        return static_cast<uint64_t>(ext80_to_i64(a));
    }
    if (u.exp >= 64) return UINT64_MAX;
    return u.sig >> (63 - u.exp);
}

SoftExt80::operator double() const noexcept { return ext80_to_double(*this); }
SoftExt80::operator float() const noexcept { return ext80_to_float(*this); }
SoftExt80::operator bool() const noexcept { return !ext80_is_zero(*this); }
SoftExt80::operator char() const noexcept { return static_cast<char>(ext80_to_i64(*this)); }
SoftExt80::operator signed char() const noexcept { return static_cast<signed char>(ext80_to_i64(*this)); }
SoftExt80::operator unsigned char() const noexcept { return static_cast<unsigned char>(ext80_to_u64(*this)); }
SoftExt80::operator short() const noexcept { return static_cast<short>(ext80_to_i64(*this)); }
SoftExt80::operator unsigned short() const noexcept { return static_cast<unsigned short>(ext80_to_u64(*this)); }
SoftExt80::operator int() const noexcept { return static_cast<int>(ext80_to_i64(*this)); }
SoftExt80::operator unsigned int() const noexcept { return static_cast<unsigned int>(ext80_to_u64(*this)); }
SoftExt80::operator long() const noexcept { return static_cast<long>(ext80_to_i64(*this)); }
SoftExt80::operator unsigned long() const noexcept { return static_cast<unsigned long>(ext80_to_u64(*this)); }
SoftExt80::operator long long() const noexcept { return static_cast<long long>(ext80_to_i64(*this)); }
SoftExt80::operator unsigned long long() const noexcept { return static_cast<unsigned long long>(ext80_to_u64(*this)); }

// --- Classification & comparisons ---

bool ext80_is_nan(SoftExt80 a) noexcept {
    return raw_exp(a) == kExpMax && (a.sig & ~kIntBit) != 0;
}

bool ext80_is_inf(SoftExt80 a) noexcept {
    return raw_exp(a) == kExpMax && a.sig == kIntBit;
}

bool ext80_is_zero(SoftExt80 a) noexcept {
    return raw_exp(a) == 0 && a.sig == 0;
}

bool ext80_eq(SoftExt80 a, SoftExt80 b) noexcept {
    if (ext80_is_nan(a) || ext80_is_nan(b)) return false;
    if (ext80_is_zero(a) && ext80_is_zero(b)) return true;
    if (ext80_is_inf(a) || ext80_is_inf(b)) {
        return ext80_is_inf(a) && ext80_is_inf(b) && sign_of(a) == sign_of(b);
    }
    const Unpacked ua = unpack_nonzero(a);
    const Unpacked ub = unpack_nonzero(b);
    return ua.sign == ub.sign && ua.exp == ub.exp && ua.sig == ub.sig;
}

bool ext80_lt(SoftExt80 a, SoftExt80 b) noexcept {
    if (ext80_is_nan(a) || ext80_is_nan(b)) return false;
    if (ext80_is_zero(a) && ext80_is_zero(b)) return false;
    const bool sa = sign_of(a);
    const bool sb = sign_of(b);
    if (sa != sb) return sa;
    if (ext80_is_zero(a)) return !sb;
    if (ext80_is_zero(b)) return sa;
    if (ext80_is_inf(a)) return sa && !ext80_is_inf(b);
    if (ext80_is_inf(b)) return !sb;
    const Unpacked ua = unpack_nonzero(a);
    const Unpacked ub = unpack_nonzero(b);
    if (ua.exp != ub.exp) return sa ? (ua.exp > ub.exp) : (ua.exp < ub.exp);
    if (ua.sig != ub.sig) return sa ? (ua.sig > ub.sig) : (ua.sig < ub.sig);
    return false;
}

bool ext80_le(SoftExt80 a, SoftExt80 b) noexcept {
    return ext80_lt(a, b) || ext80_eq(a, b);
}

// --- Core arithmetic ---

SoftExt80 ext80_fabs(SoftExt80 a) noexcept {
    return SoftExt80{a.sig, static_cast<uint16_t>(a.exp_sign & kExpMask)};
}

SoftExt80 ext80_add(SoftExt80 a, SoftExt80 b) noexcept {
    if (ext80_is_nan(a)) return a;
    if (ext80_is_nan(b)) return b;
    const bool sa = sign_of(a), sb = sign_of(b);
    if (ext80_is_inf(a)) return (ext80_is_inf(b) && sa != sb) ? kQNaN : a;
    if (ext80_is_inf(b)) return b;
    if (ext80_is_zero(a)) return ext80_is_zero(b) ? make_zero(sa && sb) : b;
    if (ext80_is_zero(b)) return a;
    return (sa == sb) ? add_mags(sa, a, b) : sub_mags(a, b);
}

SoftExt80 ext80_sub(SoftExt80 a, SoftExt80 b) noexcept {
    return ext80_add(a, -b);
}

SoftExt80 ext80_mul(SoftExt80 a, SoftExt80 b) noexcept {
    if (ext80_is_nan(a)) return a;
    if (ext80_is_nan(b)) return b;
    const bool sign = sign_of(a) != sign_of(b);
    if (ext80_is_inf(a)) return ext80_is_zero(b) ? kQNaN : make_inf(sign);
    if (ext80_is_inf(b)) return ext80_is_zero(a) ? kQNaN : make_inf(sign);
    if (ext80_is_zero(a) || ext80_is_zero(b)) return make_zero(sign);
    const Unpacked ua = unpack_nonzero(a);
    const Unpacked ub = unpack_nonzero(b);
    const u128 prod = static_cast<u128>(ua.sig) * static_cast<u128>(ub.sig);
    uint64_t hi = static_cast<uint64_t>(prod >> 64);
    uint64_t lo = static_cast<uint64_t>(prod);
    // Product is in [1, 4) * 2^(ua.exp + ub.exp) with bit 126 corresponding to 2^0.
    int32_t exp = ua.exp + ub.exp + 1;
    return round_pack(sign, exp, hi, lo);
}

SoftExt80 ext80_div(SoftExt80 a, SoftExt80 b) noexcept {
    if (ext80_is_nan(a)) return a;
    if (ext80_is_nan(b)) return b;
    const bool sign = sign_of(a) != sign_of(b);
    if (ext80_is_inf(a)) return ext80_is_inf(b) ? kQNaN : make_inf(sign);
    if (ext80_is_zero(a)) return ext80_is_zero(b) ? kQNaN : make_zero(sign);
    if (ext80_is_inf(b)) return make_zero(sign);
    if (ext80_is_zero(b)) return make_inf(sign);

    const Unpacked ua = unpack_nonzero(a);
    const Unpacked ub = unpack_nonzero(b);
    int32_t exp = ua.exp - ub.exp;
    uint64_t num = ua.sig;
    const uint64_t den = ub.sig;
    if (num >= den) {
        // Produce 65 quotient bits (64 in sig, plus round bit in rem) via exact restoring division.
        // Here num/den is in [1, 2).
    } else {
        --exp;
    }

    // Shift num left by 63 (if num >= den) or 64 (if num < den) so integer bit lands at bit 63.
    const bool shift64 = (num < den);
    uint64_t q = 0;
    u128 r = static_cast<u128>(num);
    if (shift64) {
        r <<= 1;
    }
    for (int i = 63; i >= 0; --i) {
        if (r >= den) {
            r -= den;
            q |= (uint64_t{1} << i);
        }
        r <<= 1;
    }
    // Extract exact round bit (bit 63 of rem) and sticky bit (any non-zero remainder after).
    uint64_t rem = 0;
    if (r >= den) {
        r -= den;
        rem |= (uint64_t{1} << 63);
    }
    if (r != 0) {
        rem |= 1u;
    }
    return round_pack(sign, exp, q, rem);
}

SoftExt80 ext80_sqrt(SoftExt80 a) noexcept {
    if (ext80_is_nan(a)) return a;
    if (ext80_is_zero(a)) return a;
    if (sign_of(a)) return kQNaN;
    if (ext80_is_inf(a)) return a;

    const Unpacked u = unpack_nonzero(a);
    int32_t exp = u.exp;
    // Scale radicand so its exponent is even, then shift into [2^124, 2^126) for 63-bit root.
    // Wait: we want 65 bits of root (64 significand + 1 round bit), so we need 128-bit radicand
    // + sticky; compute 64-bit exact root + compare (q*2 + 1)^2 against 4*radicand!
    u128 rad = static_cast<u128>(u.sig) << 63; // represents (sig / 2^63) * 2^126
    if (exp & 1) {
        rad <<= 1; // value in [2^126, 2^128)
        --exp;
    }
    // Wait: (u.sig << 63) is in [2^126, 2^127) and ((u.sig << 64) is in [2^127, 2^128)).
    // Both fit in u128! sqrt(rad) is in [2^63, 2^64).
    bool exact = false;
    const uint64_t q = isqrt128(rad, exact);
    uint64_t rem = 0;
    if (!exact) {
        const u128 resid = rad - static_cast<u128>(q) * static_cast<u128>(q);
        // Halfway test: is resid > q? (since (q + 0.5)^2 = q^2 + q + 0.25, and resid is integer,
        // resid >= q + 1 <=> strictly above halfway! Never exact tie for integer radicand.)
        if (resid > q) {
            rem = (uint64_t{1} << 63) | 1u;
        } else {
            rem = 1u;
        }
    }
    return round_pack(false, exp / 2, q, rem);
}

SoftExt80 ext80_floor(SoftExt80 a) noexcept {
    if (ext80_is_nan(a) || ext80_is_inf(a) || ext80_is_zero(a)) return a;
    const Unpacked u = unpack_nonzero(a);
    if (u.exp >= 63) return a;
    if (u.exp < 0) return u.sign ? -kOne : make_zero(false);
    const uint64_t frac_mask = (uint64_t{1} << (63 - u.exp)) - 1;
    const uint64_t int_sig = u.sig & ~frac_mask;
    const bool has_frac = (u.sig & frac_mask) != 0;
    const SoftExt80 trunc = make_raw(u.sign, u.exp + kExpBias, int_sig);
    return (u.sign && has_frac) ? ext80_sub(trunc, kOne) : trunc;
}

SoftExt80 ext80_ceil(SoftExt80 a) noexcept {
    if (ext80_is_nan(a) || ext80_is_inf(a) || ext80_is_zero(a)) return a;
    const Unpacked u = unpack_nonzero(a);
    if (u.exp >= 63) return a;
    if (u.exp < 0) return u.sign ? make_zero(true) : kOne;
    const uint64_t frac_mask = (uint64_t{1} << (63 - u.exp)) - 1;
    const uint64_t int_sig = u.sig & ~frac_mask;
    const bool has_frac = (u.sig & frac_mask) != 0;
    const SoftExt80 trunc = make_raw(u.sign, u.exp + kExpBias, int_sig);
    return (!u.sign && has_frac) ? ext80_add(trunc, kOne) : trunc;
}

// --- Transcendentals matching Intel x87 ---

SoftExt80 ext80_sin(SoftExt80 a) noexcept {
    if (ext80_is_nan(a)) return a;
    if (ext80_is_zero(a)) return a;
    if (ext80_is_inf(a)) return kQNaN;
    const Unpacked u = unpack_nonzero(a);
    if (u.exp >= 60) return a; // Matches x87 out-of-range passthrough for huge angles
    const ReducedAngle ra = reduce_trig_arg(a);
    switch (ra.k & 3) {
        case 0: return sin_of_reduced(ra);
        case 1: return cos_of_reduced(ra);
        case 2: return -sin_of_reduced(ra);
        default: return -cos_of_reduced(ra);
    }
}

SoftExt80 ext80_cos(SoftExt80 a) noexcept {
    if (ext80_is_nan(a)) return a;
    if (ext80_is_zero(a)) return kOne;
    if (ext80_is_inf(a)) return kQNaN;
    const Unpacked u = unpack_nonzero(a);
    if (u.exp >= 60) return a;
    const ReducedAngle ra = reduce_trig_arg(a);
    switch (ra.k & 3) {
        case 0: return cos_of_reduced(ra);
        case 1: return -sin_of_reduced(ra);
        case 2: return -cos_of_reduced(ra);
        default: return sin_of_reduced(ra);
    }
}

SoftExt80 ext80_tan(SoftExt80 a) noexcept {
    if (ext80_is_nan(a)) return a;
    if (ext80_is_zero(a)) return a;
    if (ext80_is_inf(a)) return kQNaN;
    const Unpacked u = unpack_nonzero(a);
    if (u.exp >= 60) return a;
    const ReducedAngle ra = reduce_trig_arg(a);
    if (ra.is_zero) {
        return (ra.k & 1) ? make_inf(sign_of(a)) : make_zero(sign_of(a));
    }
    if (ra.is_tiny) {
        return (ra.k & 1) ? ext80_div(-kOne, ra.r_small) : ra.r_small;
    }
    const u128 sq = eval_sin_q124(ra.rq);
    const u128 cq = eval_cos_q124(ra.rq);
    const u128 nq = (ra.k & 1) ? cq : sq;
    const u128 dq = (ra.k & 1) ? sq : cq;
    const bool neg = ra.r_neg ^ ((ra.k & 1) != 0);
    return div_q124_to_ext80(neg, nq, dq);
}

SoftExt80 ext80_atan(SoftExt80 a) noexcept {
    if (ext80_is_nan(a)) return a;
    if (ext80_is_zero(a)) return a;
    const bool neg = sign_of(a);
    const SoftExt80 x = ext80_fabs(a);
    if (ext80_is_inf(x)) return neg ? -kPiHalf : kPiHalf;
    const Unpacked u = unpack_nonzero(x);
    if (u.exp < -35) return a; // x^3/3 < 2^-106, strictly below half-ULP of 64-bit x
    const bool recip = ext80_lt(kOne, x);
    const u128 xq = recip ? ext80_mag_to_q124(ext80_div(kOne, x)) : ext80_mag_to_q124(x);
    u128 res = atan_frac_q124(xq);
    if (recip) res = kQ124_PiHalf - res;
    return q124_to_ext80(neg, res);
}

SoftExt80 ext80_atan2(SoftExt80 y, SoftExt80 x) noexcept {
    if (ext80_is_nan(y)) return y;
    if (ext80_is_nan(x)) return x;
    const bool sy = sign_of(y);
    const bool sx = sign_of(x);
    if (ext80_is_zero(y)) {
        if (sx) return sy ? -kPi : kPi;
        return make_zero(sy);
    }
    if (ext80_is_zero(x)) return sy ? -kPiHalf : kPiHalf;
    if (ext80_is_inf(y)) {
        if (ext80_is_inf(x)) {
            const SoftExt80 a = sx ? ext80_mul(SoftExt80(3), kPiQuarter) : kPiQuarter;
            return sy ? -a : a;
        }
        return sy ? -kPiHalf : kPiHalf;
    }
    if (ext80_is_inf(x)) {
        if (sx) return sy ? -kPi : kPi;
        return make_zero(sy);
    }
    const Unpacked uy = unpack_nonzero(y);
    const Unpacked ux = unpack_nonzero(x);
    // Near zero the angle itself can be too small for Q3.124. Near the
    // vertical axis the angle is near pi/2, so keep the signed correction
    // in Q3.124 until the final binary80 rounding in atan2_q124_pos.
    if (uy.exp - ux.exp < -35) {
        const SoftExt80 ratio = ext80_div(ext80_fabs(y), ext80_fabs(x));
        const SoftExt80 mag = sx ? ext80_sub(kPi, ratio) : ratio;
        return sy ? -mag : mag;
    }
    // Scale both |y| and |x| by the same power of two so max(|y|, |x|) is in [0.5, 1).
    const int32_t max_e = (uy.exp > ux.exp) ? uy.exp : ux.exp;
    const int32_t shift_y = (uy.exp - max_e - 1) + 61;
    const int32_t shift_x = (ux.exp - max_e - 1) + 61;
    auto scale_to_q124 = [](uint64_t sig, int32_t sh) noexcept -> u128 {
        if (sh >= 0) return static_cast<u128>(sig) << sh;
        const int32_t rsh = -sh;
        if (rsh > 64) return 0;
        if (rsh == 64) return (sig > (uint64_t{1} << 63)) ? 1u : 0u;
        const uint64_t out = sig >> rsh;
        const uint64_t rem = sig << (64 - rsh);
        return out + ((rem > (uint64_t{1} << 63) || (rem == (uint64_t{1} << 63) && (out & 1u))) ? 1u : 0u);
    };
    return atan2_q124_pos(sy, sx, scale_to_q124(uy.sig, shift_y), scale_to_q124(ux.sig, shift_x));
}

SoftExt80 ext80_asin(SoftExt80 a) noexcept {
    if (ext80_is_nan(a)) return a;
    if (ext80_is_zero(a)) return a;
    const bool sign = sign_of(a);
    const SoftExt80 ax = ext80_fabs(a);
    if (ext80_lt(kOne, ax)) return kQNaN;
    if (ext80_eq(ax, kOne)) return sign ? -kPiHalf : kPiHalf;
    // Factored (1 - |x|) * (1 + |x|) matches both glibc asinl and VC4.2 x87 asin
    // on exact rational boundaries (wave 320x200 p=13 and 640x480 p=5).
    const SoftExt80 root = ext80_sqrt(ext80_mul(ext80_sub(kOne, ax), ext80_add(kOne, ax)));
    return ext80_atan2(a, root);
}

} // namespace rd
