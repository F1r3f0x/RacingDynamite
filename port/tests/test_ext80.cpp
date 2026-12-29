#include <rd/core/math/ext80.hpp>

#include <cfloat>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <limits>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

using rd::SoftExt80;

#if (defined(__i386__) || defined(__x86_64__)) && LDBL_MANT_DIG == 64
#define HAS_HW_X87 1
#else
#define HAS_HW_X87 0
#endif

void require(bool ok, const std::string& msg) {
    if (!ok) throw std::runtime_error(msg);
}

void test_near_vertical() {
    // At pi/2 the binary80 spacing is 2^-63. For these exact powers of
    // two, the cubic correction to atan(x) cannot affect rounding.
    constexpr uint64_t pi_half_sig = 0xc90fdaa22168c235ULL;
    for (int gap : {34, 35, 36, 40, 60, 63}) {
        const uint64_t delta = uint64_t{1} << (63 - gap);
        for (int x_sign : {-1, 1}) {
            for (int y_sign : {-1, 1}) {
                const auto angle = rd::ext80_atan2(y_sign, std::ldexp(double(x_sign), -gap));
                require(angle.exp_sign == (y_sign < 0 ? 0xbfff : 0x3fff) &&
                        angle.sig == (x_sign < 0 ? pi_half_sig + delta : pi_half_sig - delta),
                        "near-vertical atan2 at exponent gap " + std::to_string(gap));
            }
        }
    }
}

#if HAS_HW_X87
SoftExt80 pack_ld(long double v) {
    SoftExt80 out;
    std::memcpy(&out.sig, &v, 8);
    std::memcpy(&out.exp_sign, reinterpret_cast<const char*>(&v) + 8, 2);
    return out;
}

long double unpack_ld(SoftExt80 v) {
    long double out = 0.0L;
    std::memcpy(&out, &v.sig, 8);
    std::memcpy(reinterpret_cast<char*>(&out) + 8, &v.exp_sign, 2);
    return out;
}

bool same_bits(SoftExt80 a, long double b) {
    const SoftExt80 bb = pack_ld(b);
    if (rd::ext80_is_nan(a) && std::isnan(b)) return true;
    return a.sig == bb.sig && a.exp_sign == bb.exp_sign;
}

uint64_t ulp_distance(SoftExt80 a, long double b) {
    const SoftExt80 bb = pack_ld(b);
    if (rd::ext80_is_nan(a) && std::isnan(b)) return 0;
    if (a.sig == bb.sig && a.exp_sign == bb.exp_sign) return 0;
    if (rd::ext80_is_zero(a) && b == 0.0L) return 0;
    // Map IEEE binary80 bits to monotonic unsigned order.
    __extension__ using u128 = unsigned __int128;
    auto to_ord = [](SoftExt80 x) -> u128 {
        const u128 mag = (static_cast<u128>(x.exp_sign & 0x7fffu) << 64) | x.sig;
        const u128 bias = static_cast<u128>(1) << 80;
        return (x.exp_sign & 0x8000u) ? (bias - mag) : (bias + mag);
    };
    const auto oa = to_ord(a);
    const auto ob = to_ord(bb);
    const auto diff = (oa > ob) ? (oa - ob) : (ob - oa);
    return (diff > UINT64_MAX) ? UINT64_MAX : static_cast<uint64_t>(diff);
}

long double hw_fsqrt(long double x) { __asm__("fsqrt" : "+t"(x)); return x; }
long double hw_fsin(long double x) { __asm__("fsin" : "+t"(x)); return x; }
long double hw_fcos(long double x) { __asm__("fcos" : "+t"(x)); return x; }
long double hw_fptan(long double x) {
    long double res;
    __asm__("fptan\n\tfstp %%st(0)" : "=t"(res) : "0"(x));
    return res;
}
long double hw_fpatan(long double y, long double x) {
    long double res;
    __asm__("fpatan" : "=t"(res) : "0"(x), "u"(y) : "st(1)");
    return res;
}

void test_conversions() {
    constexpr long double precise = 1.0L + 0x1p-63L;
    require(same_bits(SoftExt80(precise), precise), "long double import lost low significand bits");
    const std::vector<double> dvals = {
        0.0, -0.0, 1.0, -1.0, 0.5, -0.5, 3.141592653589793, -123456.789012345,
        1e-308, -1e-308, 5e-324, -5e-324, 1.7976931348623157e308, -1.7976931348623157e308,
        std::numeric_limits<double>::min(),
        std::numeric_limits<double>::denorm_min(),
        std::numeric_limits<double>::infinity(),
        -std::numeric_limits<double>::infinity(),
        std::numeric_limits<double>::quiet_NaN(),
    };
    for (double d : dvals) {
        const SoftExt80 s(d);
        require(same_bits(s, static_cast<long double>(d)), "double->ext80 mismatch");
        const double rt = static_cast<double>(s);
        if (std::isnan(d)) require(std::isnan(rt), "NaN double round-trip");
        else require(std::memcmp(&rt, &d, sizeof(d)) == 0, "ext80->double round-trip");
    }

    const std::vector<float> fvals = {
        0.0f, -0.0f, 1.0f, -1.0f, 3.5f, 1e-38f, 1e-45f, -1e-45f,
        std::numeric_limits<float>::max(), std::numeric_limits<float>::infinity(),
        -std::numeric_limits<float>::infinity(), std::numeric_limits<float>::quiet_NaN(),
    };
    for (float f : fvals) {
        const SoftExt80 s(f);
        require(same_bits(s, static_cast<long double>(f)), "float->ext80 mismatch");
        const float rt = static_cast<float>(s);
        if (std::isnan(f)) require(std::isnan(rt), "NaN float round-trip");
        else require(std::memcmp(&rt, &f, sizeof(f)) == 0, "ext80->float round-trip");
    }

    for (int64_t v : {int64_t{0}, int64_t{1}, int64_t{-1}, int64_t{42}, int64_t{-123456789},
                      INT64_MIN, INT64_MAX}) {
        require(same_bits(SoftExt80(v), static_cast<long double>(v)), "i64->ext80 mismatch");
    }
    for (uint64_t v : {uint64_t{0}, uint64_t{1}, uint64_t{0xdeadbeefULL}, UINT64_MAX}) {
        require(same_bits(SoftExt80(v), static_cast<long double>(v)), "u64->ext80 mismatch");
    }

    // Check rounding ties-to-even from ext80 to double (11 dropped bits, tie at 0x400).
    for (uint64_t base : {uint64_t{0x8000000000000000ULL}, uint64_t{0x8000000000000800ULL},
                          uint64_t{0xfffffffffffff800ULL}}) {
        for (uint64_t low : {uint64_t{0}, uint64_t{0x3ff}, uint64_t{0x400}, uint64_t{0x401}, uint64_t{0x7ff}}) {
            const SoftExt80 s{base | low, 0x3fffu};
            const double got = static_cast<double>(s);
            const double exp = static_cast<double>(unpack_ld(s));
            require(std::memcmp(&got, &exp, sizeof(double)) == 0, "ext80->double tie-to-even mismatch");
        }
    }
}

void test_arithmetic() {
    std::mt19937_64 rng(0x50f7e80ULL);
    auto rand_double = [&] {
        // Generate finite values spanning tiny to large exponents.
        const int exp = static_cast<int>(rng() % 200) - 100;
        const uint64_t mant = rng() & ((uint64_t{1} << 52) - 1);
        const bool sign = (rng() & 1) != 0;
        const uint64_t bits = (sign ? (uint64_t{1} << 63) : 0u) |
                              (static_cast<uint64_t>(exp + 1023) << 52) | mant;
        double d = 0.0;
        std::memcpy(&d, &bits, sizeof(d));
        return d;
    };

    const std::vector<double> special = {
        0.0, -0.0, 1.0, -1.0, 2.0, 0.5, 1e-308, -1e-308, 1e300, -1e300,
        std::numeric_limits<double>::infinity(), -std::numeric_limits<double>::infinity(),
        std::numeric_limits<double>::quiet_NaN(),
    };
    for (double a : special) {
        for (double b : special) {
            const long double la = a, lb = b;
            const SoftExt80 sa(a), sb(b);
            require(same_bits(sa + sb, la + lb), "special add");
            require(same_bits(sa - sb, la - lb), "special sub");
            require(same_bits(sa * sb, la * lb), "special mul");
            require(same_bits(sa / sb, la / lb), "special div");
            require((sa == sb) == (la == lb), "special eq");
            require((sa < sb) == (la < lb), "special lt");
            require((sa <= sb) == (la <= lb), "special le");
            require((sa > sb) == (la > lb), "special gt");
            require((sa >= sb) == (la >= lb), "special ge");
        }
        const long double la = a;
        const SoftExt80 sa(a);
        require(same_bits(rd::ext80_sqrt(sa), hw_fsqrt(la)), "special sqrt");
        require(same_bits(rd::ext80_fabs(sa), std::fabsl(la)), "special fabs");
        require(same_bits(rd::ext80_floor(sa), std::floorl(la)), "special floor");
        require(same_bits(rd::ext80_ceil(sa), std::ceill(la)), "special ceil");
    }

    // 10,000 randomized pairs: strictly 0 ULP bit-exact on all core operations.
    for (int i = 0; i < 10000; ++i) {
        const double a = rand_double();
        const double b = rand_double();
        const long double la = a, lb = b;
        const SoftExt80 sa(a), sb(b);
        require(same_bits(sa + sb, la + lb), "rand add i=" + std::to_string(i));
        require(same_bits(sa - sb, la - lb), "rand sub i=" + std::to_string(i));
        require(same_bits(sa * sb, la * lb), "rand mul i=" + std::to_string(i));
        require(same_bits(sa / sb, la / lb), "rand div i=" + std::to_string(i));
        require(same_bits(rd::ext80_sqrt(rd::ext80_fabs(sa)), hw_fsqrt(std::fabsl(la))),
                "rand sqrt i=" + std::to_string(i));
        require(same_bits(rd::ext80_floor(sa), std::floorl(la)), "rand floor i=" + std::to_string(i));
        require(same_bits(rd::ext80_ceil(sa), std::ceill(la)), "rand ceil i=" + std::to_string(i));
        require((sa < sb) == (la < lb) && (sa == sb) == (la == lb), "rand cmp");
    }

    // Subnormal ext80 round-trip arithmetic check.
    const SoftExt80 min_sub{1u, 0u};
    const SoftExt80 half_sub = min_sub / 2;
    require(same_bits(half_sub, unpack_ld(min_sub) / 2.0L), "subnormal half");
    require(same_bits(min_sub + min_sub, unpack_ld(min_sub) + unpack_ld(min_sub)), "subnormal add");
}

void test_transcendentals() {
    const long double pi_ld = 3.1415926535897932384626433832795L;
    // Exact Intel 66-bit pi/2 range-reduction signature verified against hardware fsin/fcos.
    const SoftExt80 s_pi = rd::ext80_sin(SoftExt80(pi_ld));
    const SoftExt80 s_2pi = rd::ext80_sin(SoftExt80(2.0L * pi_ld));
    const SoftExt80 c_pi2 = rd::ext80_cos(SoftExt80(0.5L * pi_ld));
    require(same_bits(s_pi, hw_fsin(pi_ld)), "sin(pi_ld) exact x87 66-bit reduction");
    require(same_bits(s_2pi, hw_fsin(2.0L * pi_ld)), "sin(2*pi_ld) exact x87 66-bit reduction");
    require(same_bits(c_pi2, hw_fcos(0.5L * pi_ld)), "cos(pi_ld/2) exact x87 66-bit reduction");

    // Wave transition progress=13, row=52 (5-12-13 triple): must produce shift == 24 exactly.
    const SoftExt80 n_s = (SoftExt80(4) / (SoftExt80(2.0) * 52) - 0.5) * 2.0;
    const volatile long double n_h_vol = (4.0L / (2.0L * 52) - 0.5L) * 2.0L;
    const long double n_h = n_h_vol;
    const SoftExt80 a_s = rd::ext80_asin(n_s);
    const long double a_h = std::asinl(n_h);
    const SoftExt80 c_s = rd::ext80_cos(a_s);
    const long double c_h = hw_fcos(a_h);
    require(same_bits(a_s, a_h), "wave progress=13 asin bit-exact");
    require(same_bits(c_s, c_h), "wave progress=13 cos(asin) bit-exact");
    const int32_t shift_s = static_cast<int32_t>(static_cast<long long>(c_s / 200 * 320 * 52 * 0.75));
    const int32_t shift_h = static_cast<int32_t>(static_cast<long long>(c_h / 200 * 320 * 52 * 0.75));
    require(shift_s == 24 && shift_s == shift_h, "wave progress=13 shift == 24");

    // Wave transition 640x480 progress=5, row=216 (norm = -0.6): must produce shift == 32 exactly.
    // Use volatile so GCC does not MPFR constant-fold std::asinl past runtime x87/glibc behavior.
    const SoftExt80 n_s2 = (SoftExt80(16) / (SoftExt80(2.0) * 40) - 0.5) * 2.0;
    const volatile long double n_h2_vol = (16.0L / (2.0L * 40) - 0.5L) * 2.0L;
    const long double n_h2 = n_h2_vol;
    const SoftExt80 a_s2 = rd::ext80_asin(n_s2);
    const long double a_h2 = std::asinl(n_h2);
    const SoftExt80 c_s2 = rd::ext80_cos(a_s2);
    const long double c_h2 = hw_fcos(a_h2);
    require(same_bits(a_s2, a_h2), "wave 640x480 progress=5 asin bit-exact");
    require(same_bits(c_s2, c_h2), "wave 640x480 progress=5 cos(asin) bit-exact");
    const int32_t shift_s2 = static_cast<int32_t>(static_cast<long long>(c_s2 / 480 * 640 * 40 * 0.75));
    const int32_t shift_h2 = static_cast<int32_t>(static_cast<long long>(c_h2 / 480 * 640 * 40 * 0.75));
    require(shift_s2 == 32 && shift_s2 == shift_h2, "wave 640x480 progress=5 shift == 32");

    // Known drift angle from test_phase7_dynamics.cpp (near 2*pi).
    const double drift_heading = 3.477144088315229;
    const double drift_vx = -0.0010064986171268863;
    const double drift_vz = -0.00035100770915462784;
    const SoftExt80 vel_angle_s = rd::ext80_atan2(SoftExt80(drift_vz), SoftExt80(drift_vx));
    const long double vel_angle_h = hw_fpatan(drift_vz, drift_vx);
    require(ulp_distance(vel_angle_s, vel_angle_h) <= 2, "drift atan2");
    const SoftExt80 diff_s = SoftExt80(drift_heading) - vel_angle_s;
    const long double diff_h = static_cast<long double>(drift_heading) - vel_angle_h;
    require(static_cast<double>(rd::ext80_sin(diff_s)) == static_cast<double>(hw_fsin(diff_h)),
            "drift sin exact double match");

    std::mt19937_64 rng(0x123456789abcdef0ULL);
    uint64_t max_sin = 0, max_cos = 0, max_tan = 0, max_atan = 0, max_atan2 = 0, max_asin = 0;

    auto check_angle = [&](double x) {
        const long double lx = x;
        const SoftExt80 sx(x);
        const uint64_t ds = ulp_distance(rd::ext80_sin(sx), hw_fsin(lx));
        const uint64_t dc = ulp_distance(rd::ext80_cos(sx), hw_fcos(lx));
        const uint64_t dt = ulp_distance(rd::ext80_tan(sx), hw_fptan(lx));
        const uint64_t da = ulp_distance(rd::ext80_atan(sx), hw_fpatan(lx, 1.0L));
        if (ds > max_sin) max_sin = ds;
        if (dc > max_cos) max_cos = dc;
        if (dt > max_tan) max_tan = dt;
        if (da > max_atan) max_atan = da;
        if (std::fabs(x) <= 1.0) {
            const uint64_t das = ulp_distance(rd::ext80_asin(sx), std::asinl(lx));
            if (das > max_asin) max_asin = das;
        }
    };

    const std::vector<double> special_angles = {
        0.0, -0.0, 1e-18, -1e-18, 1e-9, -1e-9, 0.1, -0.1, 0.25, 0.5, 0.75, 0.99999,
        1.0, -1.0, 1.5707963267948966, 3.141592653589793, 6.283185307179586,
        100.0, -100.0, 1e6, -1e6, 1e12,
    };
    for (double x : special_angles) check_angle(x);

    // Include ratios where the small input rounds to zero in Q3.124.
    for (int gap : {35, 36, 40, 63, 64, 65, 123, 124, 125, 500}) {
        for (double x : {std::ldexp(1.0, -gap), std::ldexp(-1.0, -gap)}) {
            for (double y : {1.0, -1.0}) {
                const auto d = ulp_distance(rd::ext80_atan2(y, x), hw_fpatan(y, x));
                if (d > max_atan2) max_atan2 = d;
            }
        }
    }

    std::uniform_real_distribution<double> u_small(-1.0, 1.0);
    std::uniform_real_distribution<double> u_med(-1000.0, 1000.0);
    for (int i = 0; i < 1000; ++i) {
        check_angle(u_small(rng));
        check_angle(u_med(rng));
        const double y = u_med(rng);
        const double x = u_med(rng);
        const uint64_t d2 = ulp_distance(rd::ext80_atan2(SoftExt80(y), SoftExt80(x)), hw_fpatan(y, x));
        if (d2 > max_atan2) max_atan2 = d2;
    }

    std::printf("max ULP (64-bit sig): sin=%llu cos=%llu tan=%llu atan=%llu atan2=%llu asin=%llu\n",
                static_cast<unsigned long long>(max_sin),
                static_cast<unsigned long long>(max_cos),
                static_cast<unsigned long long>(max_tan),
                static_cast<unsigned long long>(max_atan),
                static_cast<unsigned long long>(max_atan2),
                static_cast<unsigned long long>(max_asin));
    require(max_sin <= 1, "sin max ULP > 1");
    require(max_cos <= 1, "cos max ULP > 1");
    require(max_tan <= 2, "tan max ULP > 2");
    require(max_atan <= 1, "atan max ULP > 1");
    require(max_atan2 <= 1, "atan2 max ULP > 1");
    require(max_asin <= 1, "asin max ULP > 1");
}
#endif

} // namespace

int main() {
    test_near_vertical();
#if HAS_HW_X87
    test_conversions();
    test_arithmetic();
    test_transcendentals();
    std::puts("SoftExt80 verified against hardware x87 (0 ULP arithmetic/conversions, <=2 ULP trig).");
#else
    // Basic sanity checks on non-x86 hosts.
    const SoftExt80 a(3.0), b(4.0);
    require(static_cast<double>(rd::ext80_sqrt(a * a + b * b)) == 5.0, "pythagoras");
    std::puts("SoftExt80 basic sanity passed (no hardware x87 on this host).");
#endif
    return 0;
}
