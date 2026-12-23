#include "headless_backend.hpp"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <nlohmann/json.hpp>
#include <sndfile.h>

namespace rd::headless {
namespace {
constexpr i64 cd_rate = 44100, sector = cd_rate / 75;

std::string to_lower_ascii(std::string_view text) {
    std::string out(text);
    for (char& ch : out) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    return out;
}

bool supported_audio_format(int format) noexcept {
    switch (format & SF_FORMAT_TYPEMASK) {
        case SF_FORMAT_FLAC:
        case SF_FORMAT_OGG:
        case SF_FORMAT_WAV:
        case SF_FORMAT_WAVEX:
        case SF_FORMAT_MPEG:
            return true;
        default:
            return false;
    }
}

int extension_priority(std::string_view ext_lower) noexcept {
    if (ext_lower == ".flac") return 0;
    if (ext_lower == ".ogg") return 1;
    if (ext_lower == ".wav") return 2;
    if (ext_lower == ".mp3") return 3;
    return -1;
}

bool matches_track_stem(std::string_view stem_lower, i32 track) {
    const std::string plain = std::to_string(track);
    const std::string padded = (track < 10 ? "0" : "") + plain;
    return stem_lower == ("track" + padded) || stem_lower == ("track" + plain) ||
           stem_lower == ("track_" + padded) || stem_lower == ("track_" + plain) ||
           stem_lower == ("track-" + padded) || stem_lower == ("track-" + plain) ||
           stem_lower == padded || stem_lower == ("ignition" + padded) ||
           stem_lower == ("ignition_" + padded) || stem_lower == ("ignition-" + padded);
}

std::filesystem::path resolve_track_file(const std::filesystem::path& dir, i32 track) {
    std::error_code ec;
    if (dir.empty() || !std::filesystem::is_directory(dir, ec)) return {};
    // Fast path for the canonical extractor layout.
    const std::string canonical =
        std::string(track < 10 ? "track0" : "track") + std::to_string(track) + ".flac";
    if (std::filesystem::is_regular_file(dir / canonical, ec)) return dir / canonical;

    std::filesystem::path best;
    int best_prio = 999;
    for (const auto& entry : std::filesystem::directory_iterator(dir, ec)) {
        if (ec || !entry.is_regular_file(ec)) continue;
        const auto& p = entry.path();
        const int prio = extension_priority(to_lower_ascii(p.extension().string()));
        if (prio < 0) continue;
        if (!matches_track_stem(to_lower_ascii(p.stem().string()), track)) continue;
        if (prio < best_prio || (prio == best_prio && p.filename() < best.filename())) {
            best = p;
            best_prio = prio;
        }
    }
    return best;
}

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
        if (pos < 0 || pos >= info.frames) {
            pair = {};
            return true;
        }
        const i64 ch = info.channels;
        if (pos < begin || pos >= begin + valid) {
            if (pos != begin + valid && sf_seek(file, pos, SEEK_SET) != pos) return false;
            begin = pos;
            const auto count = std::min<i64>(i64(pcm.size()) / ch, info.frames - pos);
            valid = sf_readf_short(file, pcm.data(), count);
            if (valid <= 0) return false;
        }
        if (ch == 1) {
            const i16 sample = pcm[pos - begin];
            pair = {sample, sample};
        } else {
            const auto index = 2 * (pos - begin);
            pair = {pcm[index], pcm[index + 1]};
        }
        return true;
    }
};

TocCdAudio::TocCdAudio(std::filesystem::path toc) : toc_(std::move(toc)) {}
TocCdAudio::TocCdAudio(TocCdAudio&&) noexcept = default;
TocCdAudio& TocCdAudio::operator=(TocCdAudio&&) noexcept = default;

TocCdAudio TocCdAudio::from_music_dir(std::filesystem::path music_dir) {
    TocCdAudio cd(std::move(music_dir));
    cd.music_dir_mode_ = true;
    return cd;
}

bool TocCdAudio::probe_media() {
    if (toc_.empty()) return media_present_;
    std::error_code ec;
    const bool use_dir = music_dir_mode_ || std::filesystem::is_directory(toc_, ec);
    const bool ok = use_dir ? load_music_dir(toc_) : load_toc_json(toc_);
    if (!ok && media_present_) set_tracks({}, 0);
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
    track_files_.clear();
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

bool TocCdAudio::load_music_dir(const std::filesystem::path& music_dir) {
    std::error_code ec;
    if (music_dir.empty() || !std::filesystem::is_directory(music_dir, ec)) return false;

    std::vector<hal::CdTrackInfo> tracks;
    std::vector<std::filesystem::path> files;
    // Track 1 is the virtual CD data track (standard 2-second lead-in + 2-second placeholder).
    constexpr i32 data_start = 150;
    constexpr i32 data_len = 150;
    tracks.push_back({1, true, hal::CdMsf::from_frames(data_start), data_start, data_len});
    files.emplace_back();

    i64 cursor = data_start + data_len;
    for (i32 track = 2; track <= 99; ++track) {
        const auto path = resolve_track_file(music_dir, track);
        if (path.empty()) break;
        SF_INFO info{};
        SNDFILE* sf = sf_open(path.c_str(), SFM_READ, &info);
        if (!sf) break;
        sf_close(sf);
        if ((info.channels != 1 && info.channels != 2) || info.samplerate <= 0 ||
            !supported_audio_format(info.format) || info.frames <= 0)
            break;
        const i64 frames_44k =
            (info.frames * cd_rate + info.samplerate - 1) / info.samplerate;
        const i64 len_frames = std::max<i64>(1, (frames_44k + sector - 1) / sector);
        if (cursor + len_frames > 100 * 60 * 75) break;
        tracks.push_back({track, false, hal::CdMsf::from_frames(i32(cursor)), i32(cursor), i32(len_frames)});
        files.push_back(path);
        cursor += len_frames;
    }
    if (tracks.size() < 2 || !valid_tracks(tracks, i32(cursor))) return false;
    if (leadout_frame_ == i32(cursor) && music_ == music_dir && track_files_ == files &&
        std::ranges::equal(tracks_, tracks, [](const auto& a, const auto& b) {
            return a.start_frame == b.start_frame && a.is_data == b.is_data;
        })) return true;
    set_tracks(std::move(tracks), i32(cursor));
    music_ = music_dir;
    track_files_ = std::move(files);
    return true;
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
    std::filesystem::path path;
    if (std::size_t(track - 1) < track_files_.size() && !track_files_[track - 1].empty()) {
        path = track_files_[track - 1];
    } else {
        path = resolve_track_file(music_, track);
    }
    if (path.empty()) return false;
    auto next = std::make_unique<Stream>();
    next->file = sf_open(path.c_str(), SFM_READ, &next->info);
    const auto& info = next->info;
    if (!next->file || (info.channels != 1 && info.channels != 2) || info.samplerate <= 0 ||
        !supported_audio_format(info.format) || info.frames <= 0)
        return false;
    if (!music_dir_mode_ && info.format == (SF_FORMAT_FLAC | SF_FORMAT_PCM_16) &&
        info.samplerate == cd_rate && info.channels == 2) {
        const auto gap = t.length_frames * sector - info.frames;
        if (gap != 0 && !(gap == 150 * sector && track < track_count())) return false;
    }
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
            if (stream_->info.samplerate == cd_rate) {
                if (!stream_->read(offset, a) || (phase_ && !stream_->read(offset + 1, b))) {
                    playing_ = false;
                    stream_.reset();
                    return;
                }
                for (int c = 0; c < 2; ++c) {
                    const auto value = (i64(a[c]) * (rate - phase_) + i64(b[c]) * phase_) / rate;
                    stereo[i + c] = i16(std::clamp<i64>(stereo[i + c] + value, -32768, 32767));
                }
            } else {
                const double cd_pos = double(offset) + double(phase_) / double(rate);
                const double src_pos = cd_pos * double(stream_->info.samplerate) / double(cd_rate);
                const i64 s0 = i64(src_pos);
                const double frac = src_pos - double(s0);
                if (!stream_->read(s0, a) || (frac > 0.0 && !stream_->read(s0 + 1, b))) {
                    playing_ = false;
                    stream_.reset();
                    return;
                }
                for (int c = 0; c < 2; ++c) {
                    const auto value = i64(double(a[c]) * (1.0 - frac) + double(b[c]) * frac);
                    stereo[i + c] = i16(std::clamp<i64>(stereo[i + c] + value, -32768, 32767));
                }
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
