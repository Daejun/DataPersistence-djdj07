#pragma once

#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "Backup.h"
#include "History.h"
#include "JsonDocument.h"
#include "SchemaValidator.h"

namespace jsoncrud {

// 명령을 해석하고 실행해 결과 문자열을 반환한다. 콘솔 입출력(std::cout/std::cin)에는
// 의존하지 않으므로 반환값만 검사하는 방식으로 단위 테스트할 수 있다.
class CommandProcessor {
public:
    CommandProcessor();

    std::string execute(const std::vector<std::string>& args);

private:
    static constexpr const char* kBackupDir = ".backup";
    static constexpr const char* kHistoryFileSuffix = ".history.jsonl";

    JsonDocument document_;
    Backup backup_{kBackupDir};
    std::unique_ptr<History> history_;
    std::optional<SchemaValidator> schemaValidator_;

    std::string cmdLoad(const std::vector<std::string>& args);
    std::string cmdGet(const std::vector<std::string>& args) const;
    std::string cmdSet(const std::vector<std::string>& args);
    std::string cmdAdd(const std::vector<std::string>& args);
    std::string cmdDelete(const std::vector<std::string>& args);
    std::string cmdSearch(const std::vector<std::string>& args) const;
    std::string cmdValidate(const std::vector<std::string>& args) const;
    std::string cmdSchema(const std::vector<std::string>& args);
    std::string cmdHistory() const;
    std::string cmdHelp() const;

    void rejectIfSchemaViolated(const nlohmann::ordered_json& preview) const;

    void ensureLoaded() const;
    void save();
    void applyChange(const std::string& operation, const std::string& path,
                      const nlohmann::ordered_json& oldValue, const nlohmann::ordered_json& newValue);
};

} // namespace jsoncrud
