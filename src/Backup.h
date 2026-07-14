#pragma once

#include <chrono>
#include <cstdint>
#include <filesystem>
#include <functional>

namespace jsoncrud {

class Backup {
public:
    using Clock = std::function<std::chrono::system_clock::time_point()>;

    explicit Backup(std::filesystem::path backupDir, Clock clock = &std::chrono::system_clock::now);

    std::filesystem::path createBackup(const std::filesystem::path& sourceFile);

private:
    std::filesystem::path backupDir_;
    Clock clock_;
    std::uint64_t sequence_ = 0;
};

} // namespace jsoncrud
