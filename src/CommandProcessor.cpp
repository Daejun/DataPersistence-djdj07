#include "CommandProcessor.h"

#include <algorithm>
#include <chrono>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>

#include "Crud.h"
#include "Search.h"

namespace jsoncrud {

namespace {

constexpr const char* kForceFlag = "--force";

std::string nowTimestamp() {
    auto now = std::chrono::system_clock::now();
    std::time_t t = std::chrono::system_clock::to_time_t(now);
    std::ostringstream oss;
    oss << std::put_time(std::localtime(&t), "%Y-%m-%dT%H:%M:%S");
    return oss.str();
}

bool hasFlag(const std::vector<std::string>& args, const std::string& flag) {
    return std::find(args.begin(), args.end(), flag) != args.end();
}

} // namespace

CommandProcessor::CommandProcessor() = default;

void CommandProcessor::ensureLoaded() const {
    if (!document_.hasFile()) {
        throw std::runtime_error("먼저 'load <file>' 명령으로 JSON 파일을 로드하세요");
    }
}

void CommandProcessor::save() {
    backup_.createBackup(document_.currentFile());
    document_.save(document_.currentFile());
}

void CommandProcessor::applyChange(const std::string& operation, const std::string& path,
                                    const nlohmann::ordered_json& oldValue, const nlohmann::ordered_json& newValue) {
    save();
    if (history_) {
        history_->record({nowTimestamp(), operation, path, oldValue, newValue});
    }
}

void CommandProcessor::rejectIfSchemaViolated(const nlohmann::ordered_json& preview) const {
    if (!schemaValidator_) {
        return;
    }
    auto violations = schemaValidator_->validate(preview);
    if (!violations.empty()) {
        throw std::runtime_error("스키마 위반으로 적용이 취소되었습니다 (" + violations.front().path + ": " +
                                  violations.front().message + ") — 강행하려면 --force를 추가하세요");
    }
}

std::string CommandProcessor::cmdLoad(const std::vector<std::string>& args) {
    if (args.empty()) {
        throw std::invalid_argument("사용법: load <file>");
    }
    document_.load(args[0]);
    history_ = std::make_unique<History>(args[0] + kHistoryFileSuffix);
    return "로드 완료: " + args[0];
}

std::string CommandProcessor::cmdGet(const std::vector<std::string>& args) const {
    ensureLoaded();
    if (args.empty()) {
        throw std::invalid_argument("사용법: get <path>");
    }
    auto value = Crud::get(document_.root(), args[0]);
    return value.dump(2);
}

std::string CommandProcessor::cmdSet(const std::vector<std::string>& args) {
    ensureLoaded();
    if (args.size() < 2) {
        throw std::invalid_argument("사용법: set <path> <json_value> [--force]");
    }
    auto oldValue = Crud::get(document_.root(), args[0]);
    auto newValue = nlohmann::ordered_json::parse(args[1]);

    if (!hasFlag(args, kForceFlag)) {
        auto preview = document_.root();
        Crud::set(preview, args[0], newValue);
        rejectIfSchemaViolated(preview);
    }

    document_.mutate([&](nlohmann::ordered_json& root) { Crud::set(root, args[0], newValue); });
    applyChange("set", args[0], oldValue, newValue);
    return "수정 완료: " + args[0];
}

std::string CommandProcessor::cmdAdd(const std::vector<std::string>& args) {
    ensureLoaded();
    if (args.size() < 2) {
        throw std::invalid_argument("사용법: add <path> <json_value> [--force]");
    }
    auto newValue = nlohmann::ordered_json::parse(args[1]);

    if (!hasFlag(args, kForceFlag)) {
        auto preview = document_.root();
        Crud::add(preview, args[0], newValue);
        rejectIfSchemaViolated(preview);
    }

    document_.mutate([&](nlohmann::ordered_json& root) { Crud::add(root, args[0], newValue); });
    applyChange("add", args[0], nullptr, newValue);
    return "추가 완료: " + args[0];
}

std::string CommandProcessor::cmdDelete(const std::vector<std::string>& args) {
    ensureLoaded();
    if (args.empty()) {
        throw std::invalid_argument("사용법: delete <path>");
    }
    auto oldValue = Crud::get(document_.root(), args[0]);
    document_.mutate([&](nlohmann::ordered_json& root) { Crud::remove(root, args[0]); });
    applyChange("delete", args[0], oldValue, nullptr);
    return "삭제 완료: " + args[0];
}

std::string CommandProcessor::cmdSearch(const std::vector<std::string>& args) const {
    ensureLoaded();
    if (args.empty()) {
        throw std::invalid_argument("사용법: search <key>");
    }
    auto matches = Search::findByKey(document_.root(), args[0]);
    std::ostringstream oss;
    for (const auto& match : matches) {
        oss << match.path << " = " << match.value.dump() << "\n";
    }
    oss << matches.size() << "개 일치";
    return oss.str();
}

std::string CommandProcessor::cmdValidate(const std::vector<std::string>& args) const {
    ensureLoaded();
    if (args.empty()) {
        throw std::invalid_argument("사용법: validate <schema_file>");
    }
    std::ifstream in(args[0]);
    if (!in) {
        throw std::runtime_error("스키마 파일을 열 수 없습니다: " + args[0]);
    }
    nlohmann::ordered_json schemaJson;
    in >> schemaJson;

    SchemaValidator validator(schemaJson);
    auto errors = validator.validate(document_.root());
    if (errors.empty()) {
        return "검증 통과";
    }

    std::ostringstream oss;
    for (size_t i = 0; i < errors.size(); ++i) {
        if (i > 0) oss << "\n";
        oss << errors[i].path << ": " << errors[i].message;
    }
    return oss.str();
}

std::string CommandProcessor::cmdSchema(const std::vector<std::string>& args) {
    ensureLoaded();
    if (args.empty()) {
        bool wasActive = schemaValidator_.has_value();
        schemaValidator_.reset();
        return wasActive ? "스키마 연동을 해제했습니다" : "연동된 스키마가 없습니다";
    }

    std::ifstream in(args[0]);
    if (!in) {
        throw std::runtime_error("스키마 파일을 열 수 없습니다: " + args[0]);
    }
    nlohmann::ordered_json schemaJson;
    in >> schemaJson;
    schemaValidator_.emplace(schemaJson);
    return "스키마 연동 완료: " + args[0] + " (이후 set/add 시 자동 검증)";
}

std::string CommandProcessor::cmdHistory() const {
    ensureLoaded();
    if (!history_) {
        return "이력이 없습니다";
    }
    auto entries = history_->load();
    std::ostringstream oss;
    for (size_t i = 0; i < entries.size(); ++i) {
        if (i > 0) oss << "\n";
        oss << entries[i].timestamp << " [" << entries[i].operation << "] " << entries[i].path;
    }
    return oss.str();
}

std::string CommandProcessor::cmdHelp() const {
    return
        "사용 가능한 명령어:\n"
        "  load <file>\n"
        "  get <path>\n"
        "  set <path> <json_value> [--force]\n"
        "  add <path> <json_value> [--force]\n"
        "  delete <path> [--force]\n"
        "  search <key>\n"
        "  validate <schema_file>\n"
        "  schema <schema_file>   (해제: schema만 입력) — 이후 set/add 시 자동 검증\n"
        "  history\n"
        "  help\n"
        "  exit";
}

std::string CommandProcessor::execute(const std::vector<std::string>& args) {
    if (args.empty()) return "";

    const std::string& command = args[0];
    std::vector<std::string> rest(args.begin() + 1, args.end());

    try {
        if (command == "load") return cmdLoad(rest);
        if (command == "get") return cmdGet(rest);
        if (command == "set") return cmdSet(rest);
        if (command == "add") return cmdAdd(rest);
        if (command == "delete") return cmdDelete(rest);
        if (command == "search") return cmdSearch(rest);
        if (command == "validate") return cmdValidate(rest);
        if (command == "schema") return cmdSchema(rest);
        if (command == "history") return cmdHistory();
        if (command == "help") return cmdHelp();
        throw std::invalid_argument("알 수 없는 명령어입니다: " + command + " ('help' 참고)");
    } catch (const std::exception& e) {
        return std::string("오류: ") + e.what();
    }
}

} // namespace jsoncrud
