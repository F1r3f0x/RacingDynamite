// Optional Linux host helper for workspace_storage.py. No cached directory totals.
// Traverse physical entries, counting st_blocks in 512-byte units like GNU du.
#include <array>
#include <cerrno>
#include <condition_variable>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <dirent.h>
#include <fcntl.h>
#include <mutex>
#include <string>
#include <sys/stat.h>
#include <thread>
#include <unistd.h>
#include <unordered_set>
#include <vector>

namespace {
[[noreturn]] void fail(const std::string& path) {
    std::perror(path.c_str());
    std::_Exit(1); // No partial result can be used by the launcher.
}

struct Key {
    dev_t device;
    ino_t inode;
    bool operator==(const Key& k) const { return device == k.device && inode == k.inode; }
};
struct Hash {
    size_t operator()(Key k) const { return k.inode ^ (k.device * 0x9e3779b1u); }
};
struct Bucket {
    std::mutex mutex;
    std::unordered_set<Key, Hash> entries;
};
std::array<Bucket, 128> visited;

struct Directory {
    std::string path;
    Key key;
};

std::mutex lock;
std::condition_variable ready;
std::vector<Directory> pending;
size_t active = 0;

void count_entry(const struct stat& info, uint64_t& total) {
    if (S_ISDIR(info.st_mode) || info.st_nlink > 1) {
        Key key{info.st_dev, info.st_ino};
        auto& group = visited[Hash{}(key) % visited.size()];
        std::lock_guard<std::mutex> guard(group.mutex);
        if (!group.entries.insert(key).second) {
            if (S_ISDIR(info.st_mode)) {
                errno = ELOOP;
                fail("Repeated directory");
            }
            return;
        }
    }
    if (info.st_blocks < 0 || uint64_t(info.st_blocks) > (UINT64_MAX - total) / 512) {
        errno = EOVERFLOW;
        fail("Allocated byte count");
    }
    total += uint64_t(info.st_blocks) * 512;
}

void scan(const Directory& dir, uint64_t& total) {
    int fd = open(dir.path.c_str(), O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
    if (fd < 0) fail(dir.path);
    struct stat info;
    if (fstat(fd, &info)) fail(dir.path);
    if (!(dir.key == Key{info.st_dev, info.st_ino})) {
        errno = ESTALE;
        fail(dir.path);
    }
    DIR *stream = fdopendir(fd);
    if (!stream) fail(dir.path);
    std::vector<Directory> children;
    for (;;) {
        errno = 0;
        dirent *entry = readdir(stream);
        if (!entry) {
            if (errno) fail(dir.path);
            break;
        }
        const char *name = entry->d_name;
        if (!strcmp(name, ".") || !strcmp(name, "..")) continue;
        if (fstatat(fd, name, &info, AT_SYMLINK_NOFOLLOW)) fail(dir.path);
        count_entry(info, total);
        if (S_ISDIR(info.st_mode))
            children.push_back({dir.path + "/" + name, {info.st_dev, info.st_ino}});
    }
    if (closedir(stream)) fail(dir.path);
    {
        std::lock_guard<std::mutex> guard(lock);
        for (auto& child : children) pending.push_back(std::move(child));
        --active;
        if (children.empty() && active) return;
    }
    ready.notify_all();
}

void worker(uint64_t& total) {
    for (;;) {
        std::unique_lock<std::mutex> guard(lock);
        ready.wait(guard, [] { return !pending.empty() || !active; });
        if (pending.empty()) return;
        auto dir = std::move(pending.back());
        pending.pop_back();
        ++active;
        guard.unlock();
        scan(dir, total);
    }
}
} // namespace

int main(int argc, char **argv) {
    // Complete roots in argument order to attribute a shared inode to the
    // first root exactly once, including external scratch and retained roots.
    for (int i = 1; i < argc; ++i) {
        struct stat info;
        if (lstat(argv[i], &info)) fail(argv[i]);
        uint64_t total = 0;
        count_entry(info, total);
        if (S_ISDIR(info.st_mode)) {
            pending.push_back({argv[i], {info.st_dev, info.st_ino}});
            std::array<uint64_t, 4> partial{};
            std::vector<std::thread> threads;
            for (auto& value : partial) threads.emplace_back(worker, std::ref(value));
            for (auto& thread : threads) thread.join();
            for (auto value : partial) {
                if (value > UINT64_MAX - total) return 1;
                total += value;
            }
        }
        if (std::printf("%llu\t%s\n", static_cast<unsigned long long>(total), argv[i]) < 0)
            return 1;
    }
    return std::fflush(stdout) != 0;
}
