#pragma once

#include <string>
#include <vector>

#include "CommandProcessor.h"

namespace jsoncrud {

// CommandProcessor가 반환한 결과 문자열을 콘솔에 출력하는 얇은 어댑터.
// 명령 처리 로직 자체는 CommandProcessor에 있으며 여기서는 I/O만 담당한다.
class CommandDispatcher {
public:
    void execute(const std::vector<std::string>& args);

private:
    CommandProcessor processor_;
};

} // namespace jsoncrud
