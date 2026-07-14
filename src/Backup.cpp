#include "Backup.h"

#include <sstream>

namespace jsoncrud {

Backup::Backup(std::filesystem::path backupDir, Clock clock)
    : backupDir_(std::move(backupDir)), clock_(std::move(clock)) {}

std::filesystem::path Backup::createBackup(const std::filesystem::path& sourceFile) {
    std::filesystem::create_directories(backupDir_);

    auto now = clock_();
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count();

    std::ostringstream name;
    name << sourceFile.stem().string() << "_" << ms << "_" << sequence_++ << sourceFile.extension().string();

    auto dest = backupDir_ / name.str();
    std::filesystem::copy_file(sourceFile, dest, std::filesystem::copy_options::overwrite_existing);
    return dest;
}

} // namespace jsoncrud
