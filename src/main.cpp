#include <iostream>
#include <string>
#include <vector>

#include "CommandDispatcher.h"
#include "Repl.h"

int main(int argc, char** argv) {
    if (argc == 1) {
        jsoncrud::Repl repl;
        repl.run();
        return 0;
    }

    if (argc == 2 && std::string(argv[1]) == "help") {
        jsoncrud::CommandDispatcher dispatcher;
        dispatcher.execute({"help"});
        return 0;
    }

    // 단일 명령 모드는 <file> <command> [args...] 형태로 파일 로드와 명령 실행을
    // 항상 같은 프로세스 안에서 수행한다. CommandDispatcher는 프로세스마다 새로
    // 생성되므로, load만 따로 실행하는 이전 방식은 다음 명령에서 상태를 잃었다.
    if (argc < 3) {
        std::cerr << "사용법: json_crud <file> <command> [args...]  (인자 없이 실행하면 REPL, "
                     "'json_crud help'로 명령어 확인)\n";
        return 1;
    }

    jsoncrud::CommandDispatcher dispatcher;
    dispatcher.execute({"load", argv[1]});
    std::vector<std::string> args(argv + 2, argv + argc);
    dispatcher.execute(args);
    return 0;
}
