#ifndef RD_CORE_FOUNDATION_LOG_HPP
#define RD_CORE_FOUNDATION_LOG_HPP

#include <functional>
#include <rd/core/hal/vfs.hpp>
#include <rd/core/types.hpp>
#include <string>
#include <string_view>
#include <vector>

namespace rd {

// Portable replacement for decomp/src/log.c (no FILE* or fixed 32-byte CRT layout).
class LogService {
public:
    using SinkCallback = std::function<void(std::string_view)>;

    bool init(hal::IFileSystem* vfs = nullptr);
    bool shutdown();
    void set_file_name(std::string_view filename);
    void set_echo_sink(SinkCallback sink);
    void set_echo_enabled(bool enabled) noexcept { echo_to_stdout_ = enabled; }
    void set_write_to_file(bool enabled) noexcept { write_to_file_ = enabled; }

    bool active() const noexcept { return active_; }
    const std::string& file_name() const noexcept { return filename_; }
    const std::vector<std::string>& lines() const noexcept { return lines_; }

    bool write(std::string_view message);
    bool printf(const char* format, ...);
    bool flush_to_vfs();

private:
    bool active_ = false;
    bool echo_to_stdout_ = false;
    bool write_to_file_ = false;
    std::string filename_ = "Default.fil";
    hal::IFileSystem* vfs_ = nullptr;
    SinkCallback echo_sink_;
    std::vector<std::string> lines_;
    std::string file_buffer_;
};

} // namespace rd

#endif // RD_CORE_FOUNDATION_LOG_HPP
