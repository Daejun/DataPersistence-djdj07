#include <gtest/gtest.h>

#include <chrono>
#include <filesystem>
#include <fstream>
#include <string>

#include "Backup.h"

using namespace jsoncrud;

namespace {

std::filesystem::path makeTempFile(const std::string& name, const std::string& content) {
    auto path = std::filesystem::temp_directory_path() / name;
    std::ofstream out(path);
    out << content;
    return path;
}

} // namespace

TEST(BackupTest, UsesAnInjectedClockToNameTheBackupFile) {
    auto tempDir = std::filesystem::temp_directory_path() / "json_crud_backup_test_clock";
    std::filesystem::remove_all(tempDir);
    auto source = makeTempFile("json_crud_backup_source_clock.json", "{}");

    auto fixedTime = std::chrono::system_clock::time_point(std::chrono::milliseconds(123456789));
    Backup backup(tempDir, [fixedTime] { return fixedTime; });

    auto dest = backup.createBackup(source);

    EXPECT_NE(dest.string().find("123456789"), std::string::npos);
    EXPECT_TRUE(std::filesystem::exists(dest));

    std::filesystem::remove_all(tempDir);
    std::filesystem::remove(source);
}

TEST(BackupTest, ProducesUniqueFilenamesEvenWhenTheClockReadingRepeats) {
    auto tempDir = std::filesystem::temp_directory_path() / "json_crud_backup_test_collision";
    std::filesystem::remove_all(tempDir);
    auto source = makeTempFile("json_crud_backup_source_collision.json", "{}");

    auto fixedTime = std::chrono::system_clock::time_point(std::chrono::milliseconds(1));
    Backup backup(tempDir, [fixedTime] { return fixedTime; });

    auto dest1 = backup.createBackup(source);
    auto dest2 = backup.createBackup(source);

    EXPECT_NE(dest1, dest2);
    EXPECT_TRUE(std::filesystem::exists(dest1));
    EXPECT_TRUE(std::filesystem::exists(dest2));

    std::filesystem::remove_all(tempDir);
    std::filesystem::remove(source);
}
