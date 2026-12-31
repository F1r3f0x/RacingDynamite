#include <rd/enhanced/audio_override_vfs.hpp>

#include <cctype>

namespace rd::enhanced {

std::string AudioOverrideVfs::normalize_key(std::string_view rel_path) {
    std::string out;
    out.reserve(rel_path.size());
    for (char ch : rel_path) {
        if (ch == '\\') ch = '/';
        out.push_back(static_cast<char>(std::toupper(static_cast<unsigned char>(ch))));
    }
    while (!out.empty() && out.front() == '/') out.erase(out.begin());
    return out;
}

std::string AudioOverrideVfs::normalize_dir(std::string_view rel_dir) {
    std::string out = normalize_key(rel_dir);
    while (!out.empty() && out.back() == '/') out.pop_back();
    return out;
}

std::string AudioOverrideVfs::replace_ext_with_wav(std::string_view filename_upper) {
    const std::size_t dot = filename_upper.find('.');
    if (dot == std::string_view::npos) return std::string(filename_upper) + ".WAV";
    return std::string(filename_upper.substr(0, dot)) + ".WAV";
}

void AudioOverrideVfs::clear_overrides() {
    files_.clear();
    by_retail_.clear();
    entries_.clear();
}

void AudioOverrideVfs::set_override(std::string_view retail_dir, std::string_view retail_file,
                                    std::vector<u8> wav_bytes) {
    const std::string dir_u = normalize_dir(retail_dir);
    const std::string retail_u = normalize_key(retail_file);
    const std::string ov_u = replace_ext_with_wav(retail_u);
    const std::string retail_key = dir_u.empty() ? retail_u : (dir_u + "/" + retail_u);
    const std::string ov_key = dir_u.empty() ? ov_u : (dir_u + "/" + ov_u);

    if (const auto it = by_retail_.find(retail_key); it != by_retail_.end()) {
        entries_[it->second].wav_bytes = std::move(wav_bytes);
        return;
    }

    const std::size_t idx = entries_.size();
    entries_.push_back(OverrideEntry{dir_u, retail_u, ov_u, std::move(wav_bytes)});
    by_retail_.emplace(retail_key, idx);
    files_.emplace(ov_key, idx);
}

bool AudioOverrideVfs::exists(std::string_view rel_path) const {
    const std::string key = normalize_key(rel_path);
    if (files_.contains(key)) return true;
    return base_.exists(rel_path);
}

bool AudioOverrideVfs::read_file(std::string_view rel_path, std::vector<u8>& out) const {
    const std::string key = normalize_key(rel_path);
    if (const auto it = files_.find(key); it != files_.end()) {
        out = entries_[it->second].wav_bytes;
        return true;
    }
    return base_.read_file(rel_path, out);
}

bool AudioOverrideVfs::file_size(std::string_view path, std::size_t& size) const {
    const std::string key = normalize_key(path);
    if (const auto it = files_.find(key); it != files_.end()) {
        size = entries_[it->second].wav_bytes.size();
        return true;
    }
    return base_.file_size(path, size);
}

bool AudioOverrideVfs::write_user_file(std::string_view rel_path, std::span<const u8> data) {
    return base_.write_user_file(rel_path, data);
}

std::vector<std::string> AudioOverrideVfs::list_dir(std::string_view rel_dir) const {
    auto names = base_.list_dir(rel_dir);
    if (by_retail_.empty()) return names;
    const std::string dir_u = normalize_dir(rel_dir);
    for (auto& name : names) {
        const std::string key =
            dir_u.empty() ? normalize_key(name) : (dir_u + "/" + normalize_key(name));
        if (const auto it = by_retail_.find(key); it != by_retail_.end()) {
            name = entries_[it->second].override_file_upper;
        }
    }
    return names;
}

std::vector<hal::DirEntry> AudioOverrideVfs::list_dir_entries(std::string_view rel_dir) const {
    auto entries = base_.list_dir_entries(rel_dir);
    if (by_retail_.empty()) return entries;
    const std::string dir_u = normalize_dir(rel_dir);
    for (auto& e : entries) {
        if (e.is_directory) continue;
        const std::string key =
            dir_u.empty() ? normalize_key(e.name) : (dir_u + "/" + normalize_key(e.name));
        if (const auto it = by_retail_.find(key); it != by_retail_.end()) {
            e.name = entries_[it->second].override_file_upper;
        }
    }
    return entries;
}

} // namespace rd::enhanced
