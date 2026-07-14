#pragma once

#include <filesystem>

namespace jsoncrud {

class Backup {
public:
    explicit Backup(std::filesystem::path backupDir);

    std::filesystem::path createBackup(const std::filesystem::path& sourceFile);

private:
    std::filesystem::path backupDir_;
};

} // namespace jsoncrud
