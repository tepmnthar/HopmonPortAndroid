#include "SaveGame.hpp"
#include <algorithm>
#include <cerrno>
#include <cstdio>
#include <fstream>
#include <stdexcept>
#include <system_error>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <io.h>
#else
#include <fcntl.h>
#include <sys/file.h>
#include <unistd.h>
#endif

namespace hop {
namespace {
namespace fs = std::filesystem;

// Lock a separate inode. Replacing progress.txt must not release the lock.
class ProfileLock {
#ifdef _WIN32
    HANDLE handle_;
    OVERLAPPED offset_{};
#else
    int fd_;
#endif
  public:
    explicit ProfileLock(const fs::path& directory) {
        if (directory.empty())
            throw std::runtime_error("Missing save directory");
        const auto path = directory / "progress.lock";
#ifdef _WIN32
        handle_ = CreateFileW(path.c_str(), GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE,
                              nullptr, OPEN_ALWAYS, 0, nullptr);
        if (handle_ == INVALID_HANDLE_VALUE)
            throw std::system_error(GetLastError(), std::system_category(), "Opening save lock");
        if (!LockFileEx(handle_, LOCKFILE_EXCLUSIVE_LOCK, 0, 1, 0, &offset_)) {
            const auto code = GetLastError();
            CloseHandle(handle_);
            throw std::system_error(code, std::system_category(), "Locking save");
        }
#else
        fd_ = open(path.c_str(), O_RDWR | O_CREAT | O_CLOEXEC, 0600);
        if (fd_ < 0)
            throw std::system_error(errno, std::generic_category(), "Opening save lock");
        while (flock(fd_, LOCK_EX) != 0) {
            if (errno == EINTR)
                continue;
            const int code = errno;
            close(fd_);
            throw std::system_error(code, std::generic_category(), "Locking save");
        }
#endif
    }
    ~ProfileLock() {
#ifdef _WIN32
        UnlockFileEx(handle_, 0, 1, 0, &offset_);
        CloseHandle(handle_);
#else
        close(fd_);
#endif
    }
    ProfileLock(const ProfileLock&) = delete;
    ProfileLock& operator=(const ProfileLock&) = delete;
};

struct Progress {
    int unlocked = 0, level = 0;
    bool valid() const { return 1 <= level && level <= unlocked && unlocked <= 45; }
};

enum class State { Missing, Invalid, Valid };
struct Record {
    fs::path path;
    Progress progress;
    State state = State::Missing;

    explicit Record(const fs::path& file) : path(file) {
        auto status = fs::symlink_status(path);
        if (!fs::exists(status))
            return;
        if (!fs::is_regular_file(status))
            throw std::runtime_error("Expected a regular save file");
        std::ifstream in(path, std::ios::binary);
        if (!in)
            throw std::runtime_error("Cannot open save file");
        in.exceptions(std::ios::badbit);
        state = State::Invalid;
        if (in >> progress.unlocked >> progress.level) {
            in >> std::ws;
            if (in.eof() && progress.valid())
                state = State::Valid;
        }
    }
};

// An invalid record may still contain recoverable data. Never truncate it.
void preserve(const fs::path& path) {
    for (unsigned i = 1;; ++i) {
        auto copy = path;
        copy += ".damaged." + std::to_string(i);
        if (fs::copy_file(path, copy, fs::copy_options::skip_existing))
            return;
    }
}

void replace(const Record& target, const Progress& next) {
    if (target.state == State::Valid && target.progress.unlocked == next.unlocked &&
        target.progress.level == next.level)
        return;
    auto temp = target.path;
    temp += ".tmp";
    // A leftover staging file from a killed process was never committed.
    if (fs::is_regular_file(fs::symlink_status(temp)))
        fs::remove(temp);
#ifdef _WIN32
    std::FILE* file = nullptr;
    _wfopen_s(&file, temp.c_str(), L"wbx");
#else
    auto* file = std::fopen(temp.c_str(), "wbx");
#endif
    if (!file)
        throw std::runtime_error("Cannot create temporary save file");
    bool written = std::fprintf(file, "%d %d\n", next.unlocked, next.level) > 0 && std::fflush(file) == 0;
#ifdef _WIN32
    written = written && _commit(_fileno(file)) == 0;
#else
    written = written && fsync(fileno(file)) == 0;
#endif
    if (std::fclose(file) != 0 || !written)
        throw std::runtime_error("Cannot flush save file");
    if (target.state == State::Invalid)
        preserve(target.path);
#ifdef _WIN32
    if (!MoveFileExW(temp.c_str(), target.path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
        throw std::system_error(GetLastError(), std::system_category(), "Replacing save file");
#else
    fs::rename(temp, target.path);
    int dir = open(target.path.parent_path().c_str(), O_RDONLY | O_DIRECTORY | O_CLOEXEC);
    if (dir < 0)
        throw std::system_error(errno, std::generic_category(), "Opening save directory");
    const int code = fsync(dir) == 0 ? 0 : errno;
    close(dir);
    if (code)
        throw std::system_error(code, std::generic_category(), "Syncing save directory");
#endif
}

} // namespace

SaveGame::SaveGame(const std::filesystem::path& directory) : directory_(directory) {
}

bool SaveGame::load(int& unlocked, int& level) {
    error_.clear();
    try {
        ProfileLock lock(directory_);
        Record primary(directory_ / "progress.txt");
        Record backup(directory_ / "progress.bak");
        Progress result{1, 1};
        if (primary.state == State::Valid)
            result = primary.progress;
        else if (backup.state == State::Valid)
            result = backup.progress;
        else if (primary.state == State::Invalid || backup.state == State::Invalid)
            throw std::runtime_error("No valid progress record. Damaged data retained.");
        unlocked = result.unlocked;
        level = result.level;
        return true;
    } catch (const std::exception& e) {
        error_ = e.what();
        return false;
    }
}

bool SaveGame::store(int& unlocked, int level) {
    error_.clear();
    try {
        Progress next{unlocked, level};
        if (!next.valid())
            throw std::runtime_error("Invalid stage selection");
        ProfileLock lock(directory_);
        Record primary(directory_ / "progress.txt");
        Record backup(directory_ / "progress.bak");
        for (auto* record : {&primary, &backup}) {
            if (record->state == State::Valid)
                next.unlocked = std::max(next.unlocked, record->progress.unlocked);
        }
        // The primary is authoritative if interrupted before refreshing the mirror.
        replace(primary, next);
        unlocked = next.unlocked;
        replace(backup, next);
        return true;
    } catch (const std::exception& e) {
        error_ = e.what();
        return false;
    }
}

} // namespace hop
