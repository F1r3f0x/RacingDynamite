#include <rd/core/formats/audio_formats.hpp>

#include <algorithm>
#include <cctype>
#include <cstring>
#include <limits>

namespace rd::formats {

namespace {

// Audio_AllocSample's data area is owned by the decoded sample in Linux.
// Allocate only after checking the source extent, before copying any PCM.
bool allocate_sample(SoundSampleData& sample, std::size_t bytes) {
    if (bytes > std::size_t(std::numeric_limits<i32>::max())) return false;
    sample.pcm.resize(bytes);
    sample.loop_start = 0;
    return true;
}

void convert_sample_sign(SoundSampleData& sample) noexcept {
    if (sample.bits_per_sample == 8) {
        for (i32 i = 0; i < sample.length && static_cast<std::size_t>(i) < sample.pcm.size(); ++i) {
            sample.pcm[static_cast<std::size_t>(i)] ^= 0x80u;
        }
    } else if (sample.bits_per_sample == 16) {
        for (i32 i = 0; i < sample.length && static_cast<std::size_t>(i) * 2u + 1u < sample.pcm.size(); ++i) {
            sample.pcm[static_cast<std::size_t>(i) * 2u + 1u] ^= 0x80u;
        }
    }
}

std::string upper_ascii(std::string_view s) {
    std::string out(s);
    for (char& ch : out) {
        ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
    }
    return out;
}

std::string join_vfs(std::string_view dir, std::string_view name) {
    std::string out(dir);
    while (!out.empty() && (out.back() == '\\' || out.back() == '/')) {
        out.pop_back();
    }
    if (!out.empty()) out.push_back('/');
    out.append(name);
    return out;
}

} // namespace

u32 compute_reciprocal_32(u32 divisor) noexcept {
    if (divisor == 0u) return 0u; // Rule #5: guard zero divisor.
    constexpr u32 kMaxWord = 0xFFFFFFFFu;
    const u32 quotient = kMaxWord / divisor;
    const u32 remainder = kMaxWord - quotient * divisor;
    return quotient + ((remainder == divisor - 1u) ? 1u : 0u);
}

bool build_sample_envelope(SoundSampleData& sample) noexcept {
    if (sample.length <= 64) {
        sample.chunk_reciprocal = 0;
        sample.envelope_shift = 8;
        sample.envelope.fill(0);
        return false;
    }
    const i32 chunk = static_cast<i32>(static_cast<u32>(sample.length) - 1u) / 64;
    if (chunk <= 0) {
        return false;
    }
    sample.chunk_reciprocal = compute_reciprocal_32(static_cast<u32>(chunk));
    const i32 bits = sample.bits_per_sample;
    const std::size_t stride = (bits == 8) ? 1u : 2u;
    std::array<i32, 64> energy{};
    std::size_t pos = 0;

    for (std::size_t i = 0; i < 64; ++i) {
        u32 sum = 0;
        for (i32 j = 0; j < chunk; ++j) {
            i32 from = 0, to = 0;
            if (bits == 8) {
                if (pos + 1 < sample.pcm.size()) {
                    from = static_cast<i8>(sample.pcm[pos]);
                    to = static_cast<i8>(sample.pcm[pos + 1]);
                }
            } else {
                if (pos + 3 < sample.pcm.size()) {
                    i16 w0 = 0, w1 = 0;
                    std::memcpy(&w0, sample.pcm.data() + pos, 2);
                    std::memcpy(&w1, sample.pcm.data() + pos + 2, 2);
                    from = w0;
                    to = w1;
                }
            }
            const i32 delta = from - to;
            sum += static_cast<u32>(delta < 0 ? -delta : delta);
            pos += stride;
        }
        if (bits == 8) {
            sum <<= 8;
        }
        energy[i] = static_cast<i32>(sum) / chunk;
    }

    i32 peak = 0;
    for (i32 e : energy) {
        if (e > peak) peak = e;
    }
    i32 shift = 0;
    while (peak > 255) {
        peak >>= 1;
        ++shift;
    }
    sample.envelope_shift = 8 - shift;
    for (std::size_t i = 0; i < 64; ++i) {
        sample.envelope[i] = static_cast<u8>(energy[i] >> shift);
    }
    return true;
}

bool decode_wav_sample(std::span<const u8> data, SoundSampleData& out) {
    constexpr u32 kRiff = 0x46464952u;
    constexpr u32 kWave = 0x45564157u;
    constexpr u32 kFmt = 0x20746D66u;
    constexpr u32 kData = 0x61746164u;
    constexpr u32 kSmpl = 0x6C706D73u;

    out = SoundSampleData{};
    if (data.size() < 12) return false;
    BinaryReader br(data);
    u32 riff_id = 0, riff_size = 0, wave_id = 0;
    if (!br.read_u32_le(riff_id) || !br.read_u32_le(riff_size) || !br.read_u32_le(wave_id)) {
        return false;
    }
    if (riff_id != kRiff || wave_id != kWave || riff_size < 4u) {
        return false;
    }

    bool have_fmt = false, have_data = false, have_smpl = false;
    u16 tag = 0, channels = 0, block_align = 0;
    u32 rate = 0, avg_bytes = 0;
    i16 raw_bits = 0;
    u32 smpl_loops = 0, smpl_start = 0, smpl_end = 0;

    u32 consumed = 0;
    const u32 target_bytes = riff_size - 4u;
    while (consumed < target_bytes && br.remaining() >= 8) {
        u32 cid = 0;
        i32 csize = 0;
        if (!br.read_u32_le(cid) || !br.read_i32_le(csize) || csize < 0) return false;
        consumed += 8u;
        const std::size_t payload_start = br.tell();
        const std::size_t csz = static_cast<std::size_t>(csize);
        if (csz > br.remaining()) return false;

        if (cid == kFmt && csz >= 16) {
            have_fmt = true;
            br.read_u16_le(tag);
            br.read_u16_le(channels);
            br.read_u32_le(rate);
            br.read_u32_le(avg_bytes);
            br.read_u16_le(block_align);
            br.read_i16_le(raw_bits);
        } else if (cid == kData) {
            have_data = true;
            if (!allocate_sample(out, csz)) return false;
            if (!br.read_bytes(out.pcm)) return false;
        } else if (cid == kSmpl && csz >= 52) {
            have_smpl = true;
            br.seek(payload_start + 28);
            br.read_u32_le(smpl_loops);
            br.seek(payload_start + 44);
            br.read_u32_le(smpl_start);
            br.read_u32_le(smpl_end);
        }

        if (!br.seek(payload_start + csz)) return false;
        consumed += static_cast<u32>(csz);
        if ((consumed & 1u) != 0u) {
            if (!br.skip(1)) break;
            ++consumed;
        }
    }

    if (!have_fmt || !have_data || tag != 1 || channels != 1) {
        return false;
    }
    const i32 bits = (static_cast<i32>(raw_bits) + 7) & 0xF8;
    if (bits <= 0) {
        return false;
    }
    out.sample_rate = static_cast<i32>(rate);
    out.bits_per_sample = bits;
    out.length = static_cast<i32>((static_cast<u32>(out.pcm.size()) * 8u) / static_cast<u32>(bits));
    if (have_smpl && smpl_loops != 0) {
        out.loop_start = static_cast<i32>(smpl_start);
        out.loop_length = static_cast<i32>(smpl_end - smpl_start);
    } else {
        out.loop_start = 0;
        out.loop_length = out.length;
    }
    if (out.bits_per_sample == 8) {
        convert_sample_sign(out);
    }
    build_sample_envelope(out);
    if (out.loop_length == 0) {
        out.loop_length = static_cast<i32>(static_cast<u32>(out.length) - static_cast<u32>(out.loop_start));
    }
    return true;
}

bool decode_pat_sample(std::span<const u8> data, SoundSampleData& out) {
    out = SoundSampleData{};
    if (data.size() < 335) return false;
    if (std::memcmp(data.data(), "GF1PATCH110\0", 12) != 0) return false;

    BinaryReader br(data);
    i32 wave_bytes = 0, loop_start = 0, loop_end = 0;
    u16 rate = 0;
    u8 mode = 0;
    if (!br.seek(247) || !br.read_i32_le(wave_bytes) || !br.read_i32_le(loop_start) ||
        !br.read_i32_le(loop_end) || !br.read_u16_le(rate)) {
        return false;
    }
    if (!br.seek(294) || !br.read_u8(mode)) return false;
    if (wave_bytes < 0 || 335u + static_cast<std::size_t>(wave_bytes) > data.size()) {
        return false;
    }

    if (!allocate_sample(out, wave_bytes)) return false;
    std::copy_n(data.data() + 335, wave_bytes, out.pcm.begin());
    out.length = wave_bytes;
    out.loop_start = loop_start;
    out.loop_length = static_cast<i32>(static_cast<u32>(loop_end) - static_cast<u32>(loop_start));
    out.bits_per_sample = (mode & 1u) ? 16 : 8;
    out.sample_rate = rate;
    if (out.bits_per_sample == 16) {
        out.length /= 2;
        out.loop_start /= 2;
        out.loop_length /= 2;
    }
    if (mode & 2u) {
        convert_sample_sign(out);
    }
    build_sample_envelope(out);
    if (out.loop_length == 0) {
        out.loop_length = static_cast<i32>(static_cast<u32>(out.length) - static_cast<u32>(out.loop_start));
    }
    return true;
}

bool decode_xi_sample(std::span<const u8> data, SoundSampleData& out) {
    constexpr std::size_t kHeaderOffset = 0x12A; // 298
    constexpr std::size_t kHeaderSize = 40;
    out = SoundSampleData{};
    if (data.size() < kHeaderOffset + kHeaderSize) return false;

    BinaryReader br(data);
    i32 wave_bytes = 0, loop_start = 0, loop_bytes = 0;
    u8 type = 0;
    if (!br.seek(kHeaderOffset) || !br.read_i32_le(wave_bytes) ||
        !br.read_i32_le(loop_start) || !br.read_i32_le(loop_bytes)) {
        return false;
    }
    if (!br.seek(kHeaderOffset + 14u) || !br.read_u8(type)) return false;
    const std::size_t payload_off = kHeaderOffset + kHeaderSize;
    if (wave_bytes < 0 || payload_off + static_cast<std::size_t>(wave_bytes) > data.size()) {
        return false;
    }

    if (!allocate_sample(out, wave_bytes)) return false;
    std::copy_n(data.data() + payload_off, wave_bytes, out.pcm.begin());
    out.length = wave_bytes;
    out.loop_start = loop_start;
    out.loop_length = loop_bytes;
    out.bits_per_sample = (type & 0x10u) ? 16 : 8;
    out.sample_rate = 22050;
    if (out.bits_per_sample == 16) {
        out.length /= 2;
        out.loop_start /= 2;
        out.loop_length /= 2;
    }

    // XI wrapping delta accumulation (alignment-safe via memcpy for 16-bit).
    if (out.bits_per_sample == 8) {
        u8 level = 0;
        for (i32 i = 0; i < out.length && static_cast<std::size_t>(i) < out.pcm.size(); ++i) {
            level = static_cast<u8>(level + out.pcm[static_cast<std::size_t>(i)]);
            out.pcm[static_cast<std::size_t>(i)] = level;
        }
    } else if (out.bits_per_sample == 16) {
        u16 level = 0;
        for (i32 i = 0; i < out.length && static_cast<std::size_t>(i) * 2u + 1u < out.pcm.size(); ++i) {
            const std::size_t off = static_cast<std::size_t>(i) * 2u;
            u16 delta = detail::read_le_raw<u16>(out.pcm.data() + off);
            level = static_cast<u16>(level + delta);
            detail::write_le_raw<u16>(out.pcm.data() + off, level);
        }
    }
    build_sample_envelope(out);
    if (out.loop_length == 0) {
        out.loop_length = static_cast<i32>(static_cast<u32>(out.length) - static_cast<u32>(out.loop_start));
    }
    return true;
}

bool decode_rw8_sample(std::span<const u8> data, SoundSampleData& out) {
    out = SoundSampleData{};
    if (data.empty()) return false;
    if (!allocate_sample(out, data.size())) return false;
    std::copy(data.begin(), data.end(), out.pcm.begin());
    out.length = static_cast<i32>(data.size());
    out.loop_start = 0;
    out.loop_length = out.length;
    out.bits_per_sample = 8;
    out.sample_rate = 22050;
    build_sample_envelope(out);
    return true;
}

bool load_sample_group(const hal::IFileSystem& vfs, std::string_view dir_path,
                       std::vector<SoundGroupEntry>& out) {
    out.clear();
    const auto entries = vfs.list_dir_entries(dir_path);
    for (const auto& entry : entries) {
        if (entry.is_directory) continue;
        const std::string& name = entry.name;
        if (name.empty() || name[0] < '0' || name[0] > '9') continue;
        std::size_t pos = 0;
        u32 idx = 0;
        while (pos < name.size() && name[pos] >= '0' && name[pos] <= '9') {
            idx = idx * 10u + static_cast<u32>(name[pos] - '0');
            ++pos;
        }
        // Match exact suffix from the FIRST dot (Audio_LoadSampleGroup behavior).
        const std::size_t dot = name.find('.', pos);
        if (dot == std::string::npos) continue;
        const std::string ext = upper_ascii(std::string_view(name).substr(dot));
        if (ext != ".WAV" && ext != ".PAT" && ext != ".RW8" && ext != ".XI") continue;

        std::vector<u8> raw;
        if (!vfs.read_file(join_vfs(dir_path, name), raw)) return false;

        SoundGroupEntry item{};
        item.slot_index = static_cast<i32>(idx);
        item.filename = name;
        bool ok = false;
        if (ext == ".WAV") ok = decode_wav_sample(raw, item.sample);
        else if (ext == ".PAT") ok = decode_pat_sample(raw, item.sample);
        else if (ext == ".XI") ok = decode_xi_sample(raw, item.sample);
        else if (ext == ".RW8") ok = decode_rw8_sample(raw, item.sample);
        if (!ok) return false;
        out.push_back(std::move(item));
    }
    return true;
}

bool load_sample_bank(const hal::IFileSystem& vfs, std::string_view base_dir,
                      std::vector<SoundBankGroup>& out) {
    out.clear();
    for (const auto& entry : vfs.list_dir_entries(base_dir)) {
        if (!entry.is_directory || entry.name.empty() || entry.name[0] == '.') continue;
        std::size_t pos = 0;
        u32 group_idx = 0;
        while (pos < entry.name.size() && entry.name[pos] >= '0' && entry.name[pos] <= '9') {
            group_idx = group_idx * 10u + static_cast<u32>(entry.name[pos] - '0');
            ++pos;
        }
        SoundBankGroup grp{};
        grp.group_index = static_cast<i32>(group_idx);
        grp.dir_name = entry.name;
        load_sample_group(vfs, join_vfs(base_dir, entry.name), grp.samples);
        out.push_back(std::move(grp));
    }
    return true;
}

bool load_engine_inf(std::span<const u8> data, EngineInfCurves& out) {
    if (data.size() != 800u) return false;
    for (std::size_t c = 0; c < 4; ++c) {
        for (std::size_t i = 0; i < 200; ++i) {
            out.curves[c][i] = static_cast<i8>(data[c * 200u + i]);
        }
    }
    return true;
}

EngineVoiceEval evaluate_engine_voice(const EngineInfCurves& inf, f64 rpm_word) noexcept {
    i32 idx = static_cast<i32>(static_cast<u32>(static_cast<i32>(rpm_word)) * 2u);
    if (idx > 199) idx = 199;
    if (idx < 1) idx = 1;
    const std::size_t i = static_cast<std::size_t>(idx);
    EngineVoiceEval ev{};
    ev.index = idx;
    ev.frequency0_hz = static_cast<i32>(inf.curves[0][i]) * 600 + 20000;
    ev.amp0 = inf.curves[1][i - 1]; // Verified -1 offset (VA 0x004452C0)
    ev.frequency1_hz = static_cast<i32>(inf.curves[2][i]) * 600 + 20000;
    ev.amp1 = inf.curves[3][i - 1]; // Verified -1 offset
    return ev;
}

} // namespace rd::formats
