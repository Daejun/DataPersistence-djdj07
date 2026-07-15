#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <string>

#include <nlohmann/json.hpp>

#include "CommandProcessor.h"

using namespace jsoncrud;

namespace {

std::filesystem::path writeTempFile(const std::string& name, const std::string& content) {
    auto path = std::filesystem::temp_directory_path() / name;
    std::ofstream out(path);
    out << content;
    return path;
}

void cleanupArtifacts(const std::filesystem::path& jsonPath) {
    std::filesystem::remove(jsonPath);
    std::filesystem::remove(jsonPath.string() + ".history.jsonl");
    std::filesystem::remove_all(".backup");
}

} // namespace

TEST(CommandProcessorTest, LoadReturnsSuccessMessage) {
    auto path = writeTempFile("json_crud_cp_load.json", R"({"name":"Alice"})");
    CommandProcessor processor;

    auto result = processor.execute({"load", path.string()});

    EXPECT_EQ(result, "로드 완료: " + path.string());
    cleanupArtifacts(path);
}

TEST(CommandProcessorTest, CommandsBeforeLoadReportError) {
    CommandProcessor processor;

    auto result = processor.execute({"get", "name"});

    EXPECT_EQ(result, "오류: 먼저 'load <file>' 명령으로 JSON 파일을 로드하세요");
}

TEST(CommandProcessorTest, GetReturnsFormattedValue) {
    auto path = writeTempFile("json_crud_cp_get.json", R"({"name":"Alice"})");
    CommandProcessor processor;
    processor.execute({"load", path.string()});

    auto result = processor.execute({"get", "name"});

    EXPECT_EQ(result, "\"Alice\"");
    cleanupArtifacts(path);
}

TEST(CommandProcessorTest, GetOnMissingPathReturnsError) {
    auto path = writeTempFile("json_crud_cp_get_missing.json", R"({"name":"Alice"})");
    CommandProcessor processor;
    processor.execute({"load", path.string()});

    auto result = processor.execute({"get", "missing"});

    EXPECT_EQ(result, "오류: 경로를 찾을 수 없습니다: missing");
    cleanupArtifacts(path);
}

TEST(CommandProcessorTest, SetUpdatesValueAndPersistsToDisk) {
    auto path = writeTempFile("json_crud_cp_set.json", R"({"name":"Alice"})");
    CommandProcessor processor;
    processor.execute({"load", path.string()});

    auto result = processor.execute({"set", "name", "\"Bob\""});

    EXPECT_EQ(result, "수정 완료: name");

    nlohmann::ordered_json saved;
    {
        std::ifstream in(path);
        in >> saved;
    }
    EXPECT_EQ(saved["name"], "Bob");

    cleanupArtifacts(path);
}

TEST(CommandProcessorTest, AddAppendsElementToArray) {
    auto path = writeTempFile("json_crud_cp_add.json", R"({"tags":["a"]})");
    CommandProcessor processor;
    processor.execute({"load", path.string()});

    auto result = processor.execute({"add", "tags[]", "\"b\""});

    EXPECT_EQ(result, "추가 완료: tags[]");
    EXPECT_EQ(processor.execute({"get", "tags"}), "[\n  \"a\",\n  \"b\"\n]");

    cleanupArtifacts(path);
}

TEST(CommandProcessorTest, DeleteRemovesKey) {
    auto path = writeTempFile("json_crud_cp_delete.json", R"({"name":"Alice","age":30})");
    CommandProcessor processor;
    processor.execute({"load", path.string()});

    auto result = processor.execute({"delete", "age"});

    EXPECT_EQ(result, "삭제 완료: age");
    EXPECT_EQ(processor.execute({"get", "age"}), "오류: 경로를 찾을 수 없습니다: age");

    cleanupArtifacts(path);
}

TEST(CommandProcessorTest, SearchFindsMatchingKeys) {
    auto path = writeTempFile("json_crud_cp_search.json", R"({"users":[{"name":"Alice"},{"name":"Bob"}]})");
    CommandProcessor processor;
    processor.execute({"load", path.string()});

    auto result = processor.execute({"search", "name"});

    EXPECT_NE(result.find("users[0].name"), std::string::npos);
    EXPECT_NE(result.find("users[1].name"), std::string::npos);
    EXPECT_NE(result.find("2개 일치"), std::string::npos);

    cleanupArtifacts(path);
}

TEST(CommandProcessorTest, ValidatePassesWhenSchemaSatisfied) {
    auto path = writeTempFile("json_crud_cp_validate.json", R"({"name":"Alice"})");
    auto schemaPath = writeTempFile("json_crud_cp_schema.json", R"({"type":"object","required":["name"]})");
    CommandProcessor processor;
    processor.execute({"load", path.string()});

    auto result = processor.execute({"validate", schemaPath.string()});

    EXPECT_EQ(result, "검증 통과");

    cleanupArtifacts(path);
    std::filesystem::remove(schemaPath);
}

TEST(CommandProcessorTest, ValidateReportsSchemaViolation) {
    auto path = writeTempFile("json_crud_cp_validate2.json", R"({"age":30})");
    auto schemaPath = writeTempFile("json_crud_cp_schema2.json", R"({"type":"object","required":["name"]})");
    CommandProcessor processor;
    processor.execute({"load", path.string()});

    auto result = processor.execute({"validate", schemaPath.string()});

    EXPECT_EQ(result, "$.name: 필수 필드가 없습니다");

    cleanupArtifacts(path);
    std::filesystem::remove(schemaPath);
}

TEST(CommandProcessorTest, SchemaLinkRejectsSetThatViolatesSchema) {
    auto path = writeTempFile("json_crud_cp_schema_set.json", R"({"age":30})");
    auto schemaPath = writeTempFile("json_crud_cp_schema_set_schema.json",
                                     R"({"type":"object","properties":{"age":{"type":"integer"}}})");
    CommandProcessor processor;
    processor.execute({"load", path.string()});
    processor.execute({"schema", schemaPath.string()});

    auto result = processor.execute({"set", "age", "\"thirty\""});

    EXPECT_NE(result.find("오류: 스키마 위반으로 적용이 취소되었습니다"), std::string::npos);
    EXPECT_EQ(processor.execute({"get", "age"}), "30");

    cleanupArtifacts(path);
    std::filesystem::remove(schemaPath);
}

TEST(CommandProcessorTest, SchemaLinkAllowsForceOverride) {
    auto path = writeTempFile("json_crud_cp_schema_force.json", R"({"age":30})");
    auto schemaPath = writeTempFile("json_crud_cp_schema_force_schema.json",
                                     R"({"type":"object","properties":{"age":{"type":"integer"}}})");
    CommandProcessor processor;
    processor.execute({"load", path.string()});
    processor.execute({"schema", schemaPath.string()});

    auto result = processor.execute({"set", "age", "\"thirty\"", "--force"});

    EXPECT_EQ(result, "수정 완료: age");
    EXPECT_EQ(processor.execute({"get", "age"}), "\"thirty\"");

    cleanupArtifacts(path);
    std::filesystem::remove(schemaPath);
}

TEST(CommandProcessorTest, SchemaCommandTogglesActiveSchema) {
    auto path = writeTempFile("json_crud_cp_schema_toggle.json", R"({"age":30})");
    auto schemaPath = writeTempFile("json_crud_cp_schema_toggle_schema.json",
                                     R"({"type":"object","properties":{"age":{"type":"integer"}}})");
    CommandProcessor processor;
    processor.execute({"load", path.string()});

    EXPECT_EQ(processor.execute({"schema"}), "연동된 스키마가 없습니다");

    auto linked = processor.execute({"schema", schemaPath.string()});
    EXPECT_NE(linked.find("스키마 연동 완료"), std::string::npos);

    EXPECT_EQ(processor.execute({"schema"}), "스키마 연동을 해제했습니다");
    EXPECT_EQ(processor.execute({"set", "age", "\"thirty\""}), "수정 완료: age");

    cleanupArtifacts(path);
    std::filesystem::remove(schemaPath);
}

TEST(CommandProcessorTest, HistoryRecordsAppliedChanges) {
    auto path = writeTempFile("json_crud_cp_history.json", R"({"name":"Alice"})");
    CommandProcessor processor;
    processor.execute({"load", path.string()});
    processor.execute({"set", "name", "\"Bob\""});

    auto result = processor.execute({"history"});

    EXPECT_NE(result.find("[set] name"), std::string::npos);

    cleanupArtifacts(path);
}

TEST(CommandProcessorTest, UnknownCommandReturnsUnifiedErrorPrefix) {
    CommandProcessor processor;

    auto result = processor.execute({"bogus"});

    EXPECT_EQ(result, "오류: 알 수 없는 명령어입니다: bogus ('help' 참고)");
}

TEST(CommandProcessorTest, MissingArgumentReturnsUsageErrorWithUnifiedPrefix) {
    auto path = writeTempFile("json_crud_cp_usage.json", R"({"name":"Alice"})");
    CommandProcessor processor;
    processor.execute({"load", path.string()});

    auto result = processor.execute({"get"});

    EXPECT_EQ(result, "오류: 사용법: get <path>");

    cleanupArtifacts(path);
}
