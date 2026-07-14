#include <gtest/gtest.h>

#include <filesystem>
#include <nlohmann/json.hpp>

#include "History.h"

using namespace jsoncrud;

namespace {

std::filesystem::path makeTempLogPath(const std::string& name) {
    auto path = std::filesystem::temp_directory_path() / name;
    std::filesystem::remove(path);
    return path;
}

} // namespace

TEST(HistoryTest, LoadOnNonexistentFileReturnsEmpty) {
    auto path = makeTempLogPath("json_crud_history_test_missing.jsonl");

    History history(path);
    auto entries = history.load();

    EXPECT_TRUE(entries.empty());
}

TEST(HistoryTest, RecordThenLoadRoundTripsASingleEntry) {
    auto path = makeTempLogPath("json_crud_history_test_single.jsonl");
    History history(path);

    history.record({"2026-07-14T00:00:00", "set", "users[0].name",
                     nlohmann::ordered_json("Alice"), nlohmann::ordered_json("Alicia")});

    auto entries = history.load();

    ASSERT_EQ(entries.size(), 1u);
    EXPECT_EQ(entries[0].timestamp, "2026-07-14T00:00:00");
    EXPECT_EQ(entries[0].operation, "set");
    EXPECT_EQ(entries[0].path, "users[0].name");
    EXPECT_EQ(entries[0].oldValue, nlohmann::ordered_json("Alice"));
    EXPECT_EQ(entries[0].newValue, nlohmann::ordered_json("Alicia"));

    std::filesystem::remove(path);
}

TEST(HistoryTest, RecordAppendsMultipleEntriesInOrder) {
    auto path = makeTempLogPath("json_crud_history_test_multi.jsonl");
    History history(path);

    history.record({"2026-07-14T00:00:00", "set", "a", nlohmann::ordered_json(1), nlohmann::ordered_json(2)});
    history.record({"2026-07-14T00:00:01", "add", "b[]", nullptr, nlohmann::ordered_json(3)});
    history.record({"2026-07-14T00:00:02", "delete", "c", nlohmann::ordered_json(4), nullptr});

    auto entries = history.load();

    ASSERT_EQ(entries.size(), 3u);
    EXPECT_EQ(entries[0].operation, "set");
    EXPECT_EQ(entries[1].operation, "add");
    EXPECT_EQ(entries[2].operation, "delete");

    std::filesystem::remove(path);
}

TEST(HistoryTest, RecordPreservesNullOldOrNewValue) {
    auto path = makeTempLogPath("json_crud_history_test_null.jsonl");
    History history(path);

    history.record({"2026-07-14T00:00:00", "add", "users[]", nullptr, nlohmann::ordered_json{{"id", 1}}});

    auto entries = history.load();

    ASSERT_EQ(entries.size(), 1u);
    EXPECT_TRUE(entries[0].oldValue.is_null());
    EXPECT_EQ(entries[0].newValue["id"], 1);

    std::filesystem::remove(path);
}
