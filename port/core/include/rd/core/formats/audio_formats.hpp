#ifndef RD_CORE_FORMATS_AUDIO_FORMATS_HPP
#define RD_CORE_FORMATS_AUDIO_FORMATS_HPP

#include <array>
#include <rd/core/hal/vfs.hpp>
#include <rd/core/types.hpp>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace rd::formats {

struct SoundSampleData {
    std::vector<u8> pcm;
    i32 length = 0;        // sample count (bytes if 8-bit, words if 16-bit)
    i32 loop_start = 0;
    i32 loop_length = 0;
    i32 bits_per_sample = 8;
    i32 sample_rate = 22050;
    u32 chunk_reciprocal = 0;
    i32 envelope_shift = 0;
    std::array<u8, 64> envelope{};
};

// Safe version of Audio_ComputeReciprocal32 (RVA 0x58240): returns 0 on divisor 0.
u32 compute_reciprocal_32(u32 divisor) noexcept;
bool build_sample_envelope(SoundSampleData& sample) noexcept;

bool decode_wav_sample(std::span<const u8> data, SoundSampleData& out);
bool decode_pat_sample(std::span<const u8> data, SoundSampleData& out);
bool decode_xi_sample(std::span<const u8> data, SoundSampleData& out);
bool decode_rw8_sample(std::span<const u8> data, SoundSampleData& out);

struct SoundGroupEntry {
    i32 slot_index = 0;
    std::string filename;
    SoundSampleData sample;
};

struct SoundBankGroup {
    i32 group_index = 0;
    std::string dir_name;
    std::vector<SoundGroupEntry> samples;
};

bool load_sample_group(const hal::IFileSystem& vfs, std::string_view dir_path,
                       std::vector<SoundGroupEntry>& out);
bool load_sample_bank(const hal::IFileSystem& vfs, std::string_view base_dir,
                      std::vector<SoundBankGroup>& out);

// ENGINE.INF: 4 x 200 signed-byte tables (pitch0, vol0, pitch1, vol1).
struct EngineInfCurves {
    std::array<std::array<i8, 200>, 4> curves{};
};

struct EngineVoiceEval {
    i32 index = 1;
    i32 frequency0_hz = 20000;
    i8 amp0 = 0;
    i32 frequency1_hz = 20000;
    i8 amp1 = 0;
};

bool load_engine_inf(std::span<const u8> data, EngineInfCurves& out);
// Preserves Race_UpdateEngineVoice (VA 0x004452C0) clamp [1..199], pitch*600+20000, and -1 amp offset.
EngineVoiceEval evaluate_engine_voice(const EngineInfCurves& inf, f64 rpm_word) noexcept;

} // namespace rd::formats

#endif // RD_CORE_FORMATS_AUDIO_FORMATS_HPP
