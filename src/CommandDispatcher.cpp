#include "CommandDispatcher.h"

#include <chrono>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>

#include "Crud.h"
#include "Search.h"
#include "SchemaValidator.h"

namespace jsoncrud {

namespace {

std::string nowTimestamp() {
    auto now = std::chrono::system_clock::now();
    std::time_t t = std::chrono::system_clock::to_time_t(now);
    std::ostringstream oss;
    oss << std::put_time(std::localtime(&t), "%Y-%m-%dT%H:%M:%S");
    return oss.str();
}

} // namespace

CommandDispatcher::CommandDispatcher() = default;

void CommandDispatcher::ensureLoaded() const {
    if (!document_.hasFile()) {
        throw std::runtime_error("먼저 'load <file>' 명령으로 JSON 파일을 로드하세요");
    }
}

void CommandDispatcher::save() {
    backup_.createBackup(document_.currentFile());
    document_.save(document_.currentFile());
}

void CommandDispatcher::applyChange(const std::string& operation, const std::string& path,
                                     const nlohmann::json& oldValue, const nlohmann::json& newValue) {
    save();
    if (history_) {
        history_->record({nowTimestamp(), operation, path, oldValue, newValue});
    }
}

void CommandDispatcher::cmdLoad(const std::vector<std::string>& args) {
    if (args.empty()) {
        std::cout << "사용법: load <file>\n";
        return;
    }
    document_.load(args[0]);
    history_ = std::make_unique<History>(args[0] + kHistoryFileSuffix);
    std::cout << "로드 완료: " << args[0] << "\n";
}

void CommandDispatcher::cmdGet(const std::vector<std::string>& args) {
    ensureLoaded();
    if (args.empty()) {
        std::cout << "사용법: get <path>\n";
        return;
    }
    auto value = Crud::get(document_.root(), args[0]);
    std::cout << value.dump(2) << "\n";
}

void CommandDispatcher::cmdSet(const std::vector<std::string>& args) {
    ensureLoaded();
    if (args.size() < 2) {
        std::cout << "사용법: set <path> <json_value>\n";
        return;
    }
    auto oldValue = Crud::get(document_.root(), args[0]);
    auto newValue = nlohmann::json::parse(args[1]);
    Crud::set(document_.root(), args[0], newValue);
    applyChange("set", args[0], oldValue, newValue);
    std::cout << "수정 완료: " << args[0] << "\n";
}

void CommandDispatcher::cmdAdd(const std::vector<std::string>& args) {
    ensureLoaded();
    if (args.size() < 2) {
        std::cout << "사용법: add <path> <json_value>\n";
        return;
    }
    auto newValue = nlohmann::json::parse(args[1]);
    Crud::add(document_.root(), args[0], newValue);
    applyChange("add", args[0], nullptr, newValue);
    std::cout << "추가 완료: " << args[0] << "\n";
}

void CommandDispatcher::cmdDelete(const std::vector<std::string>& args) {
    ensureLoaded();
    if (args.empty()) {
        std::cout << "사용법: delete <path>\n";
        return;
    }
    auto oldValue = Crud::get(document_.root(), args[0]);
    Crud::remove(document_.root(), args[0]);
    applyChange("delete", args[0], oldValue, nullptr);
    std::cout << "삭제 완료: " << args[0] << "\n";
}

void CommandDispatcher::cmdSearch(const std::vector<std::string>& args) {
    ensureLoaded();
    if (args.empty()) {
        std::cout << "사용법: search <key>\n";
        return;
    }
    auto matches = Search::findByKey(document_.root(), args[0]);
    for (const auto& match : matches) {
        std::cout << match.path << " = " << match.value.dump() << "\n";
    }
    std::cout << matches.size() << "개 일치\n";
}

void CommandDispatcher::cmdValidate(const std::vector<std::string>& args) {
    ensureLoaded();
    if (args.empty()) {
        std::cout << "사용법: validate <schema_file>\n";
        return;
    }
    std::ifstream in(args[0]);
    if (!in) {
        std::cout << "스키마 파일을 열 수 없습니다: " << args[0] << "\n";
        return;
    }
    nlohmann::json schemaJson;
    in >> schemaJson;

    SchemaValidator validator(schemaJson);
    auto errors = validator.validate(document_.root());
    if (errors.empty()) {
        std::cout << "검증 통과\n";
        return;
    }
    for (const auto& err : errors) {
        std::cout << err.path << ": " << err.message << "\n";
    }
}

void CommandDispatcher::cmdHistory(const std::vector<std::string>&) {
    ensureLoaded();
    if (!history_) {
        std::cout << "이력이 없습니다\n";
        return;
    }
    for (const auto& entry : history_->load()) {
        std::cout << entry.timestamp << " [" << entry.operation << "] " << entry.path << "\n";
    }
}

void CommandDispatcher::cmdHelp() {
    std::cout <<
        "사용 가능한 명령어:\n"
        "  load <file>\n"
        "  get <path>\n"
        "  set <path> <json_value>\n"
        "  add <path> <json_value>\n"
        "  delete <path>\n"
        "  search <key>\n"
        "  validate <schema_file>\n"
        "  history\n"
        "  help\n"
        "  exit\n";
}

void CommandDispatcher::execute(const std::vector<std::string>& args) {
    if (args.empty()) return;

    const std::string& command = args[0];
    std::vector<std::string> rest(args.begin() + 1, args.end());

    try {
        if (command == "load") cmdLoad(rest);
        else if (command == "get") cmdGet(rest);
        else if (command == "set") cmdSet(rest);
        else if (command == "add") cmdAdd(rest);
        else if (command == "delete") cmdDelete(rest);
        else if (command == "search") cmdSearch(rest);
        else if (command == "validate") cmdValidate(rest);
        else if (command == "history") cmdHistory(rest);
        else if (command == "help") cmdHelp();
        else std::cout << "알 수 없는 명령어입니다: " << command << " ('help' 참고)\n";
    } catch (const std::exception& e) {
        std::cout << "오류: " << e.what() << "\n";
    }
}

} // namespace jsoncrud
