#include <rd/core/foundation/chunk_reader.hpp>

namespace rd {

bool ChunkStream::enter(u16& out_id) {
    const u32 start = cursor_;
    u16 id = 0;
    u32 len = 0;
    if (!read_u16(id) || !read_u32(len)) {
        cursor_ = start;
        return false;
    }
    stack_.push_back(Frame{start, len});
    out_id = id;
    return true;
}

bool ChunkStream::leave() {
    if (stack_.empty()) return false;
    const Frame top = stack_.back();
    stack_.pop_back();
    const u64 end = static_cast<u64>(top.start) + static_cast<u64>(top.length);
    cursor_ = (end <= data_.size()) ? static_cast<u32>(end) : static_cast<u32>(data_.size());
    return true;
}

bool ChunkStream::has_remaining() const noexcept {
    if (stack_.empty()) return false;
    const Frame& top = stack_.back();
    const u64 end = static_cast<u64>(top.start) + static_cast<u64>(top.length);
    return end > static_cast<u64>(cursor_);
}

bool ChunkStream::read_u8(u8& out) noexcept {
    BinaryReader br(data_.subspan(cursor_));
    if (!br.read_u8(out)) return false;
    cursor_ += 1;
    return true;
}

bool ChunkStream::read_u16(u16& out) noexcept {
    BinaryReader br(data_.subspan(cursor_));
    if (!br.read_u16_le(out)) return false;
    cursor_ += 2;
    return true;
}

bool ChunkStream::read_u32(u32& out) noexcept {
    BinaryReader br(data_.subspan(cursor_));
    if (!br.read_u32_le(out)) return false;
    cursor_ += 4;
    return true;
}

bool ChunkStream::read_f32(f32& out) noexcept {
    BinaryReader br(data_.subspan(cursor_));
    if (!br.read_f32_le(out)) return false;
    cursor_ += 4;
    return true;
}

bool ChunkStream::read_cstring(std::string& out) {
    out.clear();
    while (cursor_ < data_.size()) {
        const u8 b = data_[cursor_++];
        if (b == 0) return true;
        out.push_back(static_cast<char>(b));
    }
    return false;
}

} // namespace rd
