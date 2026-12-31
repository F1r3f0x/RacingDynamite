#ifndef RD_CORE_TYPES_HPP
#define RD_CORE_TYPES_HPP

#include <bit>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <span>
#include <string_view>
#include <type_traits>

namespace rd {

using u8 = std::uint8_t;
using i8 = std::int8_t;
using u16 = std::uint16_t;
using i16 = std::int16_t;
using u32 = std::uint32_t;
using i32 = std::int32_t;
using u64 = std::uint64_t;
using i64 = std::int64_t;
using f32 = float;
using f64 = double;

// Ignition relies on signed byte indices (fonts, delta PCM); enforce -fsigned-char on ARM & x86.
static_assert(std::is_signed_v<char>, "port/core must be compiled with -fsigned-char");
static_assert(sizeof(f32) == 4 && sizeof(f64) == 8, "IEEE-754 float/double sizes required");
static_assert(std::endian::native == std::endian::little, "Little-endian host required");

// Compact 32-bit pool index replacing 32-bit raw pointers in command streams & spatial grids.
template <typename Tag>
struct PoolHandle {
    static constexpr u32 kInvalid = 0xFFFFFFFFu;
    u32 value = kInvalid;

    constexpr bool valid() const noexcept { return value != kInvalid; }
    constexpr explicit operator bool() const noexcept { return valid(); }
    constexpr bool operator==(const PoolHandle&) const noexcept = default;
};

namespace detail {

template <typename T>
inline T read_le_raw(const u8* ptr) noexcept {
    using UnsignedT = std::conditional_t<
        sizeof(T) == 1, u8,
        std::conditional_t<sizeof(T) == 2, u16,
        std::conditional_t<sizeof(T) == 4, u32, u64>>>;
    UnsignedT raw = 0;
    std::memcpy(&raw, ptr, sizeof(UnsignedT));
    if constexpr (std::endian::native == std::endian::big && sizeof(UnsignedT) > 1) {
        UnsignedT swapped = 0;
        for (std::size_t i = 0; i < sizeof(UnsignedT); ++i) {
            swapped |= ((raw >> (i * 8)) & 0xFFu) << ((sizeof(UnsignedT) - 1 - i) * 8);
        }
        raw = swapped;
    }
    T out{};
    std::memcpy(&out, &raw, sizeof(T));
    return out;
}

template <typename T>
inline void write_le_raw(u8* ptr, T value) noexcept {
    using UnsignedT = std::conditional_t<
        sizeof(T) == 1, u8,
        std::conditional_t<sizeof(T) == 2, u16,
        std::conditional_t<sizeof(T) == 4, u32, u64>>>;
    UnsignedT raw = 0;
    std::memcpy(&raw, &value, sizeof(T));
    if constexpr (std::endian::native == std::endian::big && sizeof(UnsignedT) > 1) {
        UnsignedT swapped = 0;
        for (std::size_t i = 0; i < sizeof(UnsignedT); ++i) {
            swapped |= ((raw >> (i * 8)) & 0xFFu) << ((sizeof(UnsignedT) - 1 - i) * 8);
        }
        raw = swapped;
    }
    std::memcpy(ptr, &raw, sizeof(UnsignedT));
}

} // namespace detail

// Alignment-safe, endian-safe little-endian binary reader (zero UB on ARM & UBSan).
class BinaryReader {
public:
    explicit BinaryReader(std::span<const u8> data) noexcept : data_(data) {}

    std::size_t tell() const noexcept { return pos_; }
    std::size_t size() const noexcept { return data_.size(); }
    std::size_t remaining() const noexcept { return data_.size() - pos_; }

    bool seek(std::size_t offset) noexcept {
        if (offset > data_.size()) return false;
        pos_ = offset;
        return true;
    }

    bool skip(std::size_t count) noexcept {
        if (count > remaining()) return false;
        pos_ += count;
        return true;
    }

    bool read_bytes(std::span<u8> dst) noexcept {
        if (dst.size() > remaining()) return false;
        if (!dst.empty()) {
            std::memcpy(dst.data(), data_.data() + pos_, dst.size());
            pos_ += dst.size();
        }
        return true;
    }

    bool read_u8(u8& out) noexcept { return read_impl(out); }
    bool read_i8(i8& out) noexcept { return read_impl(out); }
    bool read_u16_le(u16& out) noexcept { return read_impl(out); }
    bool read_i16_le(i16& out) noexcept { return read_impl(out); }
    bool read_u32_le(u32& out) noexcept { return read_impl(out); }
    bool read_i32_le(i32& out) noexcept { return read_impl(out); }
    bool read_f32_le(f32& out) noexcept { return read_impl(out); }
    bool read_f64_le(f64& out) noexcept { return read_impl(out); }

private:
    template <typename T>
    bool read_impl(T& out) noexcept {
        if (sizeof(T) > remaining()) return false;
        out = detail::read_le_raw<T>(data_.data() + pos_);
        pos_ += sizeof(T);
        return true;
    }

    std::span<const u8> data_;
    std::size_t pos_ = 0;
};

class BinaryWriter {
public:
    explicit BinaryWriter(std::span<u8> data) noexcept : data_(data) {}

    std::size_t tell() const noexcept { return pos_; }
    std::size_t remaining() const noexcept { return data_.size() - pos_; }

    bool write_u8(u8 v) noexcept { return write_impl(v); }
    bool write_i8(i8 v) noexcept { return write_impl(v); }
    bool write_u16_le(u16 v) noexcept { return write_impl(v); }
    bool write_i16_le(i16 v) noexcept { return write_impl(v); }
    bool write_u32_le(u32 v) noexcept { return write_impl(v); }
    bool write_i32_le(i32 v) noexcept { return write_impl(v); }
    bool write_f32_le(f32 v) noexcept { return write_impl(v); }
    bool write_f64_le(f64 v) noexcept { return write_impl(v); }

private:
    template <typename T>
    bool write_impl(T v) noexcept {
        if (sizeof(T) > remaining()) return false;
        detail::write_le_raw<T>(data_.data() + pos_, v);
        pos_ += sizeof(T);
        return true;
    }

    std::span<u8> data_;
    std::size_t pos_ = 0;
};

} // namespace rd

#endif // RD_CORE_TYPES_HPP
