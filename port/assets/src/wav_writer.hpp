#pragma once

#include <cstdint>
#include <span>
#include <vector>

namespace rd::assets::detail {

inline void write_le16(std::vector<std::uint8_t>& out, std::uint16_t v) {
    out.push_back(static_cast<std::uint8_t>(v & 0xFFu));
    out.push_back(static_cast<std::uint8_t>((v >> 8) & 0xFFu));
}

inline void write_le32(std::vector<std::uint8_t>& out, std::uint32_t v) {
    out.push_back(static_cast<std::uint8_t>(v & 0xFFu));
    out.push_back(static_cast<std::uint8_t>((v >> 8) & 0xFFu));
    out.push_back(static_cast<std::uint8_t>((v >> 16) & 0xFFu));
    out.push_back(static_cast<std::uint8_t>((v >> 24) & 0xFFu));
}

// inclusive_smpl_end=true writes standard RIFF smpl dwEnd (last looped frame index inclusive)
// for external audio editors and libsndfile; false writes exclusive loop_end as expected by
// frozen rd_core::formats::decode_wav_sample.
inline std::vector<std::uint8_t> build_mono_u8_wav(std::span<const std::uint8_t> samples,
                                                   int sample_rate, bool looped, int loop_start,
                                                   int loop_end,
                                                   bool inclusive_smpl_end = false) {
    const std::uint32_t data_size = static_cast<std::uint32_t>(samples.size());
    const std::uint32_t data_pad = (data_size & 1u);
    const std::uint32_t smpl_chunk_total = looped ? (8u + 36u + 24u) : 0u;
    const std::uint32_t riff_size = 4u + (8u + 16u) + (8u + data_size + data_pad) + smpl_chunk_total;

    std::vector<std::uint8_t> wav;
    wav.reserve(8u + riff_size);
    wav.insert(wav.end(), {'R', 'I', 'F', 'F'});
    write_le32(wav, riff_size);
    wav.insert(wav.end(), {'W', 'A', 'V', 'E'});

    // fmt chunk: PCM mono 8-bit unsigned
    wav.insert(wav.end(), {'f', 'm', 't', ' '});
    write_le32(wav, 16u);
    write_le16(wav, 1u); // PCM
    write_le16(wav, 1u); // mono
    write_le32(wav, static_cast<std::uint32_t>(sample_rate));
    write_le32(wav, static_cast<std::uint32_t>(sample_rate)); // byte rate
    write_le16(wav, 1u); // block align
    write_le16(wav, 8u); // bits per sample

    // data chunk
    wav.insert(wav.end(), {'d', 'a', 't', 'a'});
    write_le32(wav, data_size);
    wav.insert(wav.end(), samples.begin(), samples.end());
    if (data_pad) wav.push_back(0x80u);

    if (looped) {
        // smpl chunk: 36-byte header + one 24-byte loop entry
        wav.insert(wav.end(), {'s', 'm', 'p', 'l'});
        write_le32(wav, 60u);
        write_le32(wav, 0u); // manufacturer
        write_le32(wav, 0u); // product
        write_le32(wav, static_cast<std::uint32_t>(1'000'000'000.0 / sample_rate));
        write_le32(wav, 60u); // MIDI unity note
        write_le32(wav, 0u);  // MIDI pitch fraction
        write_le32(wav, 0u);  // SMPTE format
        write_le32(wav, 0u);  // SMPTE offset
        write_le32(wav, 1u);  // num sample loops
        write_le32(wav, 0u);  // sampler data bytes
        // Loop record (24 bytes)
        write_le32(wav, 0u); // cue point ID
        write_le32(wav, 0u); // type = forward
        const std::uint32_t smpl_end =
            (inclusive_smpl_end && loop_end > loop_start)
                ? static_cast<std::uint32_t>(loop_end - 1)
                : static_cast<std::uint32_t>(loop_end);
        write_le32(wav, static_cast<std::uint32_t>(loop_start));
        write_le32(wav, smpl_end);
        write_le32(wav, 0u); // fraction
        write_le32(wav, 0u); // play count (infinite)
    }
    return wav;
}

} // namespace rd::assets::detail
