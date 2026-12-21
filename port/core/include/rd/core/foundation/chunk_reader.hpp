#ifndef RD_CORE_FOUNDATION_CHUNK_READER_HPP
#define RD_CORE_FOUNDATION_CHUNK_READER_HPP

#include <rd/core/types.hpp>
#include <span>
#include <string>
#include <vector>

namespace rd {

// Bounds-checked nested chunk stream (port of decomp/src/chunk_input.c).
class ChunkStream {
public:
    explicit ChunkStream(std::span<const u8> data) noexcept : data_(data) {}

    u32 cursor() const noexcept { return cursor_; }
    void set_cursor(u32 pos) noexcept { cursor_ = (pos <= data_.size()) ? pos : static_cast<u32>(data_.size()); }
    std::size_t size() const noexcept { return data_.size(); }
    std::size_t depth() const noexcept { return stack_.size(); }

    bool enter(u16& out_id);
    bool leave();
    bool has_remaining() const noexcept;

    bool read_u8(u8& out) noexcept;
    bool read_u16(u16& out) noexcept;
    bool read_u32(u32& out) noexcept;
    bool read_f32(f32& out) noexcept;
    bool read_cstring(std::string& out);

private:
    struct Frame {
        u32 start = 0;
        u32 length = 0;
    };

    std::span<const u8> data_;
    u32 cursor_ = 0;
    std::vector<Frame> stack_;
};

} // namespace rd

#endif // RD_CORE_FOUNDATION_CHUNK_READER_HPP
