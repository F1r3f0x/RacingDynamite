#include "headless_backend.hpp"

#include <algorithm>
#include <cctype>
#include <fcntl.h>
#include <fstream>
#include <nlohmann/json.hpp>
#include <sndfile.h>
#include <sys/stat.h>
#include <unistd.h>
#include <utility>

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

struct ScopedFd {
    int fd = -1;
    explicit ScopedFd(int value) : fd(value) {}
    ScopedFd(const ScopedFd&) = delete;
    ScopedFd& operator=(const ScopedFd&) = delete;
    ~ScopedFd() {
        if (fd >= 0) close(fd);
    }
};

std::filesystem::path normalize_dir_path(const std::filesystem::path& path) {
    auto dir = path.lexically_normal();
    if (dir.has_relative_path() && !dir.has_filename()) dir = dir.parent_path();
    return dir;
}

int open_nofollow_regular(const std::filesystem::path& file_path,
                          const std::filesystem::path& pack_root,
                          const std::string& relative_path) {
    constexpr int kDirFlags = O_RDONLY | O_NOFOLLOW | O_DIRECTORY | O_CLOEXEC;
    constexpr int kFileFlags = O_RDONLY | O_NOFOLLOW | O_CLOEXEC | O_NONBLOCK | O_NOCTTY;
    int raw_fd = -1;
    if (!pack_root.empty() && !relative_path.empty()) {
        if (relative_path.size() >= 4096 ||
            relative_path.find_first_of("\\:\0", 0, 3) != std::string::npos) {
            return -1;
        }
        ScopedFd dir_fd(open(normalize_dir_path(pack_root).c_str(), kDirFlags));
        if (dir_fd.fd < 0) return -1;
        int cur_fd = dir_fd.fd;
        bool owns_cur = false;
        std::size_t start = 0;
        for (;;) {
            const auto end = relative_path.find('/', start);
            const auto part = relative_path.substr(start, end - start);
            if (part.empty() || part == "." || part == "..") {
                if (owns_cur) close(cur_fd);
                return -1;
            }
            const bool last = (end == std::string::npos);
            const int next_fd = openat(cur_fd, part.c_str(), last ? kFileFlags : kDirFlags);
            if (owns_cur) close(cur_fd);
            if (next_fd < 0) return -1;
            if (last) {
                raw_fd = next_fd;
                break;
            }
            cur_fd = next_fd;
            owns_cur = true;
            start = end + 1;
        }
    } else {
        if (file_path.empty()) return -1;
        raw_fd = open(file_path.c_str(), kFileFlags);
    }
    if (raw_fd < 0) return -1;
    struct stat st{};
    if (fstat(raw_fd, &st) < 0 || !S_ISREG(st.st_mode) || st.st_size <= 0) {
        close(raw_fd);
        return -1;
    }
    return raw_fd;
}

SNDFILE* open_sndfile_nofollow(const std::filesystem::path& file_path,
                               const std::filesystem::path& pack_root,
                               const std::string& relative_path, SF_INFO& info) {
    info = {};
    const int fd = open_nofollow_regular(file_path, pack_root, relative_path);
    if (fd < 0) return nullptr;
    SNDFILE* sf = sf_open_fd(fd, SFM_READ, &info, SF_TRUE);
    if (!sf) {
        // libsndfile does not take ownership of fd when sf_open_fd fails.
        close(fd);
    }
    return sf;
}

bool probe_audio_file(const std::filesystem::path& path, i32& out_len_frames,
                      const std::filesystem::path& pack_root = {},
                      const std::string& relative_path = {}) {
    if (path.empty() && (pack_root.empty() || relative_path.empty())) return false;
    SF_INFO info{};
    SNDFILE* sf = open_sndfile_nofollow(path, pack_root, relative_path, info);
    if (!sf) return false;
    sf_close(sf);
    if ((info.channels != 1 && info.channels != 2) || info.samplerate <= 0 ||
        !supported_audio_format(info.format) || info.frames <= 0) {
        return false;
    }
    const i64 frames_44k =
        (info.frames * cd_rate + info.samplerate - 1) / info.samplerate;
    out_len_frames = static_cast<i32>(std::max<i64>(1, (frames_44k + sector - 1) / sector));
    return true;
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
            if (pos != begin + valid && sf_seek(file, pos, SEEK_SET) != pos) {
                pair = {};
                return true;
            }
            begin = pos;
            const auto count = std::min<i64>(i64(pcm.size()) / ch, info.frames - pos);
            valid = sf_readf_short(file, pcm.data(), count);
            if (valid <= 0) {
                pair = {};
                return true;
            }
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
    bool ok = false;
    if (!toc_.empty()) {
        std::error_code ec;
        const bool use_dir = music_dir_mode_ || std::filesystem::is_directory(toc_, ec);
        ok = use_dir ? load_music_dir(toc_) : load_toc_json(toc_);
    }
    if (!ok && has_track_overrides()) {
        ok = load_overrides_only();
    }
    if (!ok && !toc_.empty() && media_present_) set_tracks({}, 0);
    return media_present_;
}

TocCdAudio::~TocCdAudio() = default;

void TocCdAudio::set_track_override(i32 track, std::filesystem::path path) {
    if (track < 2 || track >= static_cast<i32>(track_overrides_.size())) return;
    track_overrides_[static_cast<std::size_t>(track)] = TrackOverride{std::move(path), {}, {}};
}

void TocCdAudio::set_track_override(i32 track, std::filesystem::path pack_root,
                                    std::string relative_path) {
    if (track < 2 || track >= static_cast<i32>(track_overrides_.size())) return;
    std::filesystem::path full = pack_root / relative_path;
    track_overrides_[static_cast<std::size_t>(track)] =
        TrackOverride{std::move(full), std::move(pack_root), std::move(relative_path)};
}

void TocCdAudio::clear_track_overrides() {
    for (auto& ov : track_overrides_) ov = {};
}

bool TocCdAudio::has_track_overrides() const noexcept {
    for (const auto& ov : track_overrides_) {
        if (!ov.file_path.empty()) return true;
    }
    return false;
}

std::filesystem::path TocCdAudio::resolved_track_file(i32 track) const {
    if (track < 1 || static_cast<std::size_t>(track - 1) >= track_files_.size()) return {};
    return track_files_[static_cast<std::size_t>(track - 1)];
}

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
    active_overrides_.clear();
    track_is_override_.clear();
    stream_.reset();
    sample_ = 0;
    end_sample_ = 0;
    phase_ = rate_ = 0;
}

bool TocCdAudio::load_overrides_only() {
    if (!has_track_overrides()) return false;
    std::vector<hal::CdTrackInfo> tracks;
    std::vector<std::filesystem::path> files;
    std::vector<TrackOverride> active_ov;
    std::vector<bool> is_override;
    constexpr i32 data_start = 150;
    constexpr i32 data_len = 150;
    tracks.push_back({1, true, hal::CdMsf::from_frames(data_start), data_start, data_len});
    files.emplace_back();
    active_ov.emplace_back();
    is_override.push_back(false);

    i64 cursor = data_start + data_len;
    for (i32 track = 2; track <= 99; ++track) {
        const auto& ov = track_overrides_[static_cast<std::size_t>(track)];
        if (ov.file_path.empty()) break;
        i32 len_frames = 0;
        if (!probe_audio_file(ov.file_path, len_frames, ov.pack_root, ov.relative_path)) break;
        if (cursor + len_frames > 100 * 60 * 75) break;
        tracks.push_back(
            {track, false, hal::CdMsf::from_frames(i32(cursor)), i32(cursor), len_frames});
        files.push_back(ov.file_path);
        active_ov.push_back(ov);
        is_override.push_back(true);
        cursor += len_frames;
    }
    if (tracks.size() < 2 || !valid_tracks(tracks, i32(cursor))) return false;
    if (leadout_frame_ == i32(cursor) && music_.empty() && track_files_ == files &&
        active_overrides_ == active_ov && track_is_override_ == is_override &&
        std::ranges::equal(tracks_, tracks, [](const auto& a, const auto& b) {
            return a.start_frame == b.start_frame && a.is_data == b.is_data;
        })) {
        return true;
    }
    set_tracks(std::move(tracks), i32(cursor));
    track_files_ = std::move(files);
    active_overrides_ = std::move(active_ov);
    track_is_override_ = std::move(is_override);
    return true;
}

bool TocCdAudio::load_toc_json(const std::filesystem::path& path) {
    std::ifstream input(path);
    if (!input) return false;
    try {
        const auto document = nlohmann::json::parse(input);
        const auto kernel = document.value("kernel_toc", nlohmann::json(nullptr));
        const auto toc = kernel.is_null() ? cue_toc(document.at("cue_tracks")) : kernel;
        const auto base_leadout = toc.at("leadout_frame").get<i64>();
        if (base_leadout <= 0 || base_leadout > 100 * 60 * 75) return false;
        std::vector<hal::CdTrackInfo> tracks;
        for (const auto& entry : toc.at("tracks")) {
            const auto number = entry.at("track").get<i64>();
            const auto start = entry.at("frame").get<i64>();
            const auto& type = entry.at("type");
            if (number > 99 || number != i64(tracks.size() + 1) || start < 0 || start >= base_leadout ||
                (type != "audio" && type != "data"))
                return false;
            tracks.push_back(
                {i32(number), type == "data", hal::CdMsf::from_frames(i32(start)), i32(start), 0});
        }
        for (std::size_t i = 0; i < tracks.size(); ++i)
            tracks[i].length_frames =
                i32(i + 1 < tracks.size() ? tracks[i + 1].start_frame : base_leadout) -
                tracks[i].start_frame;
        if (!valid_tracks(tracks, i32(base_leadout))) return false;

        const auto music_dir = path.parent_path() / "music";
        std::vector<std::filesystem::path> files(tracks.size());
        std::vector<TrackOverride> active_ov(tracks.size());
        std::vector<bool> is_override(tracks.size(), false);
        bool any_length_changed = false;
        i64 cursor = tracks.front().start_frame;
        for (std::size_t i = 0; i < tracks.size(); ++i) {
            auto& t = tracks[i];
            if (!t.is_data) {
                const auto& ov = track_overrides_[static_cast<std::size_t>(t.track)];
                i32 ov_len = 0;
                if (!ov.file_path.empty() &&
                    probe_audio_file(ov.file_path, ov_len, ov.pack_root, ov.relative_path)) {
                    files[i] = ov.file_path;
                    active_ov[i] = ov;
                    is_override[i] = true;
                    if (ov_len != t.length_frames) {
                        t.length_frames = ov_len;
                        any_length_changed = true;
                    }
                } else {
                    files[i] = resolve_track_file(music_dir, t.track);
                }
            }
            if (cursor + t.length_frames > 100 * 60 * 75) return false;
            if (any_length_changed) {
                t.start_frame = i32(cursor);
                t.start_msf = hal::CdMsf::from_frames(t.start_frame);
            }
            cursor += t.length_frames;
        }
        const i32 leadout = any_length_changed ? i32(cursor) : i32(base_leadout);
        if (!valid_tracks(tracks, leadout)) return false;

        // A repeated status query must not rewind a playing track. Track
        // indices and lengths follow from the validated starts and lead-out.
        if (leadout_frame_ == leadout && music_ == music_dir && track_files_ == files &&
            active_overrides_ == active_ov && track_is_override_ == is_override &&
            std::ranges::equal(tracks_, tracks, [](const auto& a, const auto& b) {
                return a.start_frame == b.start_frame && a.is_data == b.is_data;
            })) return true;
        set_tracks(std::move(tracks), leadout);
        music_ = music_dir;
        track_files_ = std::move(files);
        active_overrides_ = std::move(active_ov);
        track_is_override_ = std::move(is_override);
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
    std::vector<TrackOverride> active_ov;
    std::vector<bool> is_override;
    // Track 1 is the virtual CD data track (standard 2-second lead-in + 2-second placeholder).
    constexpr i32 data_start = 150;
    constexpr i32 data_len = 150;
    tracks.push_back({1, true, hal::CdMsf::from_frames(data_start), data_start, data_len});
    files.emplace_back();
    active_ov.emplace_back();
    is_override.push_back(false);

    i64 cursor = data_start + data_len;
    for (i32 track = 2; track <= 99; ++track) {
        std::filesystem::path path;
        TrackOverride chosen_ov;
        i32 len_frames = 0;
        bool ov_used = false;
        const auto& ov = track_overrides_[static_cast<std::size_t>(track)];
        if (!ov.file_path.empty() &&
            probe_audio_file(ov.file_path, len_frames, ov.pack_root, ov.relative_path)) {
            path = ov.file_path;
            chosen_ov = ov;
            ov_used = true;
        } else {
            path = resolve_track_file(music_dir, track);
            if (path.empty() || !probe_audio_file(path, len_frames)) break;
        }
        if (cursor + len_frames > 100 * 60 * 75) break;
        tracks.push_back(
            {track, false, hal::CdMsf::from_frames(i32(cursor)), i32(cursor), len_frames});
        files.push_back(std::move(path));
        active_ov.push_back(std::move(chosen_ov));
        is_override.push_back(ov_used);
        cursor += len_frames;
    }
    if (tracks.size() < 2 || !valid_tracks(tracks, i32(cursor))) return false;
    if (leadout_frame_ == i32(cursor) && music_ == music_dir && track_files_ == files &&
        active_overrides_ == active_ov && track_is_override_ == is_override &&
        std::ranges::equal(tracks_, tracks, [](const auto& a, const auto& b) {
            return a.start_frame == b.start_frame && a.is_data == b.is_data;
        })) return true;
    set_tracks(std::move(tracks), i32(cursor));
    music_ = music_dir;
    track_files_ = std::move(files);
    active_overrides_ = std::move(active_ov);
    track_is_override_ = std::move(is_override);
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
    const std::size_t idx = static_cast<std::size_t>(track - 1);
    const bool is_ov = idx < track_is_override_.size() && track_is_override_[idx];
    if (!is_ov && music_.empty() && (idx >= track_files_.size() || track_files_[idx].empty())) {
        return true;
    }
    if (stream_ && stream_->track == track) return true;
    std::filesystem::path path;
    if (idx < track_files_.size() && !track_files_[idx].empty()) {
        path = track_files_[idx];
    } else if (!music_.empty()) {
        path = resolve_track_file(music_, track);
    }
    if (path.empty()) return false;
    auto next = std::make_unique<Stream>();
    if (is_ov && idx < active_overrides_.size()) {
        const auto& ov = active_overrides_[idx];
        next->file = open_sndfile_nofollow(ov.file_path, ov.pack_root, ov.relative_path,
                                           next->info);
    } else {
        next->file = open_sndfile_nofollow(path, {}, {}, next->info);
    }
    const auto& info = next->info;
    if (!next->file || (info.channels != 1 && info.channels != 2) || info.samplerate <= 0 ||
        !supported_audio_format(info.format) || info.frames <= 0)
        return false;
    if (!is_ov && !music_dir_mode_ && info.format == (SF_FORMAT_FLAC | SF_FORMAT_PCM_16) &&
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
    end_sample_ = i64(leadout_frame_) * sector;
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
                current_frame_ = std::max(0, tracks_[current_track_ - 1].start_frame +
                                                 tracks_[current_track_ - 1].length_frames - 1);
                playing_ = false;
                return;
            }
            ++current_track_;
        }
    }
}
} // namespace rd::headless
