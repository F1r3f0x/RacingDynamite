#include <rd/core/foundation/log.hpp>

#include <cstdarg>
#include <cstdio>

namespace rd {

bool LogService::init(hal::IFileSystem* vfs) {
    vfs_ = vfs;
    active_ = true;
    file_buffer_.clear();
    lines_.clear();
    if (write_to_file_ && vfs_ == nullptr) {
        return false;
    }
    return true;
}

bool LogService::shutdown() {
    const bool ok = flush_to_vfs();
    active_ = false;
    return ok;
}

void LogService::set_file_name(std::string_view filename) {
    filename_.assign(filename);
}

void LogService::set_echo_sink(SinkCallback sink) {
    echo_sink_ = std::move(sink);
}

bool LogService::write(std::string_view message) {
    if (!active_) {
        return false;
    }
    lines_.emplace_back(message);
    if (echo_to_stdout_ && echo_sink_) {
        echo_sink_(message);
    }
    if (write_to_file_) {
        if (vfs_ == nullptr) {
            return false;
        }
        file_buffer_.append(message);
        return flush_to_vfs();
    }
    return true;
}

bool LogService::printf(const char* format, ...) {
    if (!active_ || format == nullptr) {
        return false;
    }
    char buffer[512];
    va_list ap;
    va_start(ap, format);
    const int n = std::vsnprintf(buffer, sizeof(buffer), format, ap);
    va_end(ap);
    if (n < 0) {
        return false;
    }
    const std::size_t len = (static_cast<std::size_t>(n) < sizeof(buffer))
        ? static_cast<std::size_t>(n)
        : (sizeof(buffer) - 1);
    return write(std::string_view(buffer, len));
}

bool LogService::flush_to_vfs() {
    if (!write_to_file_ || vfs_ == nullptr) {
        return true;
    }
    const auto span = std::span<const u8>(
        reinterpret_cast<const u8*>(file_buffer_.data()),
        file_buffer_.size());
    return vfs_->write_user_file(filename_, span);
}

} // namespace rd
