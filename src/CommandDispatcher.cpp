#include "CommandDispatcher.h"

#include <algorithm>
#include <iostream>

namespace jsoncrud {

namespace {

constexpr const char* kForceFlag = "--force";

bool hasForceFlag(const std::vector<std::string>& args) {
    return std::find(args.begin(), args.end(), kForceFlag) != args.end();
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

    // --force는 여기서 소비하지 않고 그대로 전달한다. delete는 그 값을 읽지 않으므로
    // 무해하고, set/add는 CommandProcessor가 스키마 강행 여부 판단에 사용한다.
    std::cout << processor_.execute(args) << "\n";
}

} // namespace jsoncrud
