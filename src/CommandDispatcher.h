#pragma once

#include <memory>
#include <string>
#include <vector>

#include "Backup.h"
#include "History.h"
#include "JsonDocument.h"

namespace jsoncrud {

class CommandDispatcher {
public:
    CommandDispatcher();

    void execute(const std::vector<std::string>& args);

private:
    static constexpr const char* kBackupDir = ".backup";
    static constexpr const char* kHistoryFileSuffix = ".history.jsonl";

    JsonDocument document_;
    Backup backup_{kBackupDir};
    std::unique_ptr<History> history_;

    void cmdLoad(const std::vector<std::string>& args);
    void cmdGet(const std::vector<std::string>& args);
    void cmdSet(const std::vector<std::string>& args);
    void cmdAdd(const std::vector<std::string>& args);
    void cmdDelete(const std::vector<std::string>& args);
    void cmdSearch(const std::vector<std::string>& args);
    void cmdValidate(const std::vector<std::string>& args);
    void cmdHistory(const std::vector<std::string>& args);
    void cmdHelp();

    void ensureLoaded() const;
    void save();
    void applyChange(const std::string& operation, const std::string& path,
                      const nlohmann::json& oldValue, const nlohmann::json& newValue);
};

} // namespace jsoncrud
