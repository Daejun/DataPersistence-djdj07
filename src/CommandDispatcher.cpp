#include "CommandDispatcher.h"

#include <algorithm>
#include <iostream>

namespace jsoncrud {

namespace {

constexpr const char* kForceFlag = "--force";

bool hasForceFlag(const std::vector<std::string>& args) {
    return std::find(args.begin(), args.end(), kForceFlag) != args.end();
}

std::vector<std::string> withoutForceFlag(const std::vector<std::string>& args) {
    std::vector<std::string> result;
    for (const auto& arg : args) {
        if (arg != kForceFlag) {
            result.push_back(arg);
        }
    }
    return result;
}

bool confirmDelete(const std::string& path) {
    std::cout << "'" << path << "' 경로를 삭제할까요? 계속하려면 y를 입력하세요: ";
    std::string answer;
    std::getline(std::cin, answer);
    return answer == "y" || answer == "Y";
}

} // namespace

void CommandDispatcher::execute(const std::vector<std::string>& args) {
    if (args.empty()) return;

    if (args[0] == "delete" && args.size() > 1 && !hasForceFlag(args)) {
        if (!confirmDelete(args[1])) {
            std::cout << "삭제를 취소했습니다.\n";
            return;
        }
    }

    std::cout << processor_.execute(withoutForceFlag(args)) << "\n";
}

} // namespace jsoncrud
