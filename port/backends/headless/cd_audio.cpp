#include "headless_backend.hpp"

#include <algorithm>
#include <fstream>
#include <nlohmann/json.hpp>
#include <sndfile.h>

namespace rd::headless {
namespace {
constexpr i64 cd_rate = 44100, sector = cd_rate / 75;

// A headless extraction can have no kernel TOC. File sectors already
// include INDEX 00 gaps, so add only the lead-in and explicit PREGAPs.
nlohmann::json cue_toc(const nlohmann::json& entries) {
    nlohmann::json toc;
    i64 offset = 150;
    for (const auto& entry : entries) {
        const auto gap = entry.at("pregap_frames").get<i64>();
        const auto first = entry.at("file_start_sector").get<i64>();
        const auto end = entry.at("file_end_sector").get<i64>();
        if (gap < 0 || gap > 450000 || first < 0 || first >= end || end > 450000 || offset > 450000)
            return {};
        offset += gap;
        toc["tracks"].push_back({{"track", entry.at("track")},
                                 {"type", entry.at("mode") == "AUDIO" ? "audio" : "data"},
                                 {"frame", offset + first}});
        toc["leadout_frame"] = offset + end;
    }
    return toc;
}

bool valid_tracks(const std::vector<hal::CdTrackInfo>& tracks, i32 leadout) {
    if (tracks.empty() || tracks.size() > 99 || leadout <= 0 || leadout > 100 * 60 * 75) return false;
    for (std::size_t i = 0; i < tracks.size(); ++i) {
        const auto& t = tracks[i];
        const i32 end = i + 1 < tracks.size() ? tracks[i + 1].start_frame : leadout;
        if (t.track != i32(i + 1) || t.start_frame < 0 || t.start_frame >= end ||
            i64(t.start_frame) + t.length_frames != end || t.start_msf.to_frames() != t.start_frame)
            return false;
    }
    return true;
}
} // namespace

struct TocCdAudio::Stream {
    SF_INFO info{};
    SNDFILE* file = nullptr;
    std::array<i16, 8192> pcm{};
    i64 begin = 0, valid = 0;
    i32 track = 0;
    ~Stream() {
        if (file) sf_close(file);
    }

    bool read(i64 pos, std::array<i16, 2>& pair) {
        // The extractor omits the silent INDEX 00 sectors before the following track.
        if (pos >= info.frames) {
            pair = {};
            return true;
        }
        if (pos < begin || pos >= begin + valid) {
            if (pos != begin + valid && sf_seek(file, pos, SEEK_SET) != pos) return false;
            begin = pos;
            const auto count = std::min<i64>(pcm.size() / 2, info.frames - pos);
            valid = sf_readf_short(file, pcm.data(), count);
            if (valid != count) return false;
        }
        const auto index = 2 * (pos - begin);
        pair = {pcm[index], pcm[index + 1]};
        return true;
    }
};

TocCdAudio::TocCdAudio(std::filesystem::path toc) : toc_(std::move(toc)) {}

bool TocCdAudio::probe_media() {
    if (!toc_.empty() && !load_toc_json(toc_) && media_present_)
        set_tracks({}, 0);
    return media_present_;
}

TocCdAudio::~TocCdAudio() = default;

void TocCdAudio::set_tracks(std::vector<hal::CdTrackInfo> tracks, i32 leadout) {
    media_present_ = valid_tracks(tracks, leadout);
    tracks_ = media_present_ ? std::move(tracks) : std::vector<hal::CdTrackInfo>{};
    leadout_frame_ = media_present_ ? leadout : 0;
    // Wine mcicda on CDEmu reports 127:00:00 and track zero before the
    // first seek. This is a drive status value, never a playback offset.
    constexpr hal::CdMsf idle{127, 0, 0};
    current_frame_ = media_present_ ? idle.to_frames() : 0;
    current_track_ = 0;
    playing_ = false;
    music_.clear();
    stream_.reset();
    sample_ = 0;
    end_sample_ = 0;
    phase_ = rate_ = 0;
}

bool TocCdAudio::load_toc_json(const std::filesystem::path& path) {
    std::ifstream input(path);
    if (!input) return false;
    try {
        const auto document = nlohmann::json::parse(input);
        const auto kernel = document.value("kernel_toc", nlohmann::json(nullptr));
        const auto toc = kernel.is_null() ? cue_toc(document.at("cue_tracks")) : kernel;
        const auto leadout = toc.at("leadout_frame").get<i64>();
        if (leadout <= 0 || leadout > 100 * 60 * 75) return false;
        std::vector<hal::CdTrackInfo> tracks;
        for (const auto& entry : toc.at("tracks")) {
            const auto number = entry.at("track").get<i64>();
            const auto start = entry.at("frame").get<i64>();
            const auto& type = entry.at("type");
            if (number > 99 || number != i64(tracks.size() + 1) || start < 0 || start >= leadout ||
                (type != "audio" && type != "data"))
                return false;
            tracks.push_back(
                {i32(number), type == "data", hal::CdMsf::from_frames(i32(start)), i32(start), 0});
        }
        for (std::size_t i = 0; i < tracks.size(); ++i)
            tracks[i].length_frames =
                i32(i + 1 < tracks.size() ? tracks[i + 1].start_frame : leadout) - tracks[i].start_frame;
        if (!valid_tracks(tracks, i32(leadout))) return false;
        // A repeated status query must not rewind a playing track. Track
        // indices and lengths follow from the validated starts and lead-out.
        if (leadout_frame_ == leadout && music_ == path.parent_path() / "music" &&
            std::ranges::equal(tracks_, tracks, [](const auto& a, const auto& b) {
                return a.start_frame == b.start_frame && a.is_data == b.is_data;
            })) return true;
        set_tracks(std::move(tracks), i32(leadout));
        music_ = path.parent_path() / "music";
        return true;
    } catch (const nlohmann::json::exception&) {
        return false;
    }
}

bool TocCdAudio::query_track(i32 track, hal::CdTrackInfo& out) const noexcept {
    if (track < 1 || track > track_count()) return false;
    out = tracks_[track - 1];
    return true;
}

bool TocCdAudio::select_track(i32 track) {
    hal::CdTrackInfo t;
    if (!query_track(track, t) || t.is_data) return false;
    if (music_.empty() || (stream_ && stream_->track == track)) return true;
    auto next = std::make_unique<Stream>();
    const auto path =
        music_ / (std::string(track < 10 ? "track0" : "track") + std::to_string(track) + ".flac");
    next->file = sf_open(path.c_str(), SFM_READ, &next->info);
    const auto& info = next->info;
    if (!next->file || info.channels != 2 || info.samplerate != cd_rate ||
        info.format != (SF_FORMAT_FLAC | SF_FORMAT_PCM_16) || info.frames <= 0)
        return false;
    const auto gap = t.length_frames * sector - info.frames;
    if (gap != 0 && !(gap == 150 * sector && track < track_count())) return false;
    next->track = track;
    stream_ = std::move(next);
    return true;
}

bool TocCdAudio::seek_frame(i32 frame) {
    if (!media_present_ || frame < tracks_.front().start_frame || frame >= leadout_frame_) return false;
    const auto next = std::upper_bound(tracks_.begin(), tracks_.end(), frame,
                                       [](i32 n, const auto& t) { return n < t.start_frame; });
    current_track_ = i32(next - tracks_.begin());
    current_frame_ = frame;
    sample_ = frame * sector;
    phase_ = 0;
    playing_ = false;
    return true;
}

bool TocCdAudio::play_range(i32 first, i32 last) {
    if (first < 0 || last < first || last >= leadout_frame_) return false;
    const auto it = std::find_if(tracks_.begin(), tracks_.end(), [&](const auto& t) {
        return first >= t.start_frame && first < t.start_frame + t.length_frames;
    });
    if (it == tracks_.end() || !select_track(it->track)) return false;
    seek_frame(first);
    end_sample_ = (last + 1) * sector;
    playing_ = true;
    return true;
}

bool TocCdAudio::resume() {
    if (sample_ >= end_sample_ || !select_track(current_track_)) return false;
    playing_ = true;
    return true;
}

bool TocCdAudio::close() {
    playing_ = false;
    stream_.reset();
    sample_ = 0;
    end_sample_ = 0;
    phase_ = 0;
    rate_ = 0;
    current_track_ = 0;
    return true;
}

void TocCdAudio::mix_into(std::span<i16> stereo, u32 rate) {
    if (!playing_ || !rate || stereo.size() % 2) return;
    if (rate_ != rate) {
        phase_ = rate_ ? u32(u64(phase_) * rate / rate_) : 0;
        rate_ = rate;
    }
    for (std::size_t i = 0; i < stereo.size(); i += 2) {
        const auto& track = tracks_[current_track_ - 1];
        const i64 offset = sample_ - track.start_frame * sector;
        if (stream_ && audio_enabled_) {
            std::array<i16, 2> a{}, b{};
            if (!stream_->read(offset, a) || (phase_ && !stream_->read(offset + 1, b))) {
                playing_ = false;
                stream_.reset();
                return;
            }
            for (int c = 0; c < 2; ++c) {
                const auto value = (i64(a[c]) * (rate - phase_) + i64(b[c]) * phase_) / rate;
                stereo[i + c] = i16(std::clamp<i64>(stereo[i + c] + value, -32768, 32767));
            }
        }
        // Keep the fractional source cursor across output callbacks and track changes.
        const u64 next = u64(phase_) + cd_rate;
        sample_ += i64(next / rate);
        phase_ = u32(next % rate);
        if (sample_ >= end_sample_) {
            sample_ = end_sample_;
            current_frame_ = i32(end_sample_ / sector) - 1;
            playing_ = false;
            return;
        }
        current_frame_ = i32(sample_ / sector);
        while (current_frame_ >=
               tracks_[current_track_ - 1].start_frame + tracks_[current_track_ - 1].length_frames) {
            if (!select_track(current_track_ + 1)) {
                playing_ = false;
                return;
            }
            ++current_track_;
        }
    }
}
} // namespace rd::headless
