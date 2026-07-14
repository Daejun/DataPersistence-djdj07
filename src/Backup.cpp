#include "Backup.h"

#include <chrono>
#include <sstream>

namespace jsoncrud {

Backup::Backup(std::filesystem::path backupDir) : backupDir_(std::move(backupDir)) {}

std::filesystem::path Backup::createBackup(const std::filesystem::path& sourceFile) {
    std::filesystem::create_directories(backupDir_);

    auto now = std::chrono::system_clock::now();
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count();

    std::ostringstream name;
    name << sourceFile.stem().string() << "_" << ms << sourceFile.extension().string();

    auto dest = backupDir_ / name.str();
    std::filesystem::copy_file(sourceFile, dest, std::filesystem::copy_options::overwrite_existing);
    return dest;
}

} // namespace jsoncrud
