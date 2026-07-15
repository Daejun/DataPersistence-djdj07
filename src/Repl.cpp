#include "Repl.h"

#include <cctype>
#include <iostream>
#include <string>
#include <vector>

#include "CommandDispatcher.h"

namespace jsoncrud {

namespace {

// 공백으로 토큰을 나누되, "..."/{...}/[...]로 시작하는 토큰은 그 안에 공백이 있어도
// 닫는 짝을 만날 때까지 하나의 토큰으로 취급한다. JSON 값(예: {"name": "Bob Smith"})을
// 통째로 하나의 인자로 넘기면서도, search/schema처럼 여러 개의 짧은 인자를 받는 명령도
// 지원하기 위한 절충안이다. 완전한 JSON 문법 검증은 이후 nlohmann::json::parse가 한다.
std::vector<std::string> tokenize(const std::string& line) {
    std::vector<std::string> tokens;
    size_t i = 0;
    const size_t n = line.size();

    while (i < n) {
        while (i < n && std::isspace(static_cast<unsigned char>(line[i]))) ++i;
        if (i >= n) break;

        size_t start = i;
        char open = line[i];

        if (open == '"' || open == '{' || open == '[') {
            char close = (open == '"') ? '"' : (open == '{' ? '}' : ']');
            bool inString = false;
            int depth = 0;
            for (; i < n; ++i) {
                char ch = line[i];
                if (open == '"') {
                    if (ch == '\\' && i + 1 < n) {
                        ++i;
                        continue;
                    }
                    if (ch == '"' && i > start) {
                        ++i;
                        break;
                    }
                } else {
                    if (ch == '"') {
                        inString = !inString;
                    } else if (!inString) {
                        if (ch == open) ++depth;
                        else if (ch == close && --depth == 0) {
                            ++i;
                            break;
                        }
                    }
                }
            }
            tokens.push_back(line.substr(start, i - start));
        } else {
            while (i < n && !std::isspace(static_cast<unsigned char>(line[i]))) ++i;
            tokens.push_back(line.substr(start, i - start));
        }
    }

    return tokens;
}

} // namespace

void Repl::run() {
    CommandDispatcher dispatcher;
    std::string line;

    std::cout << "json_crud REPL. 'help' 입력, 'exit'로 종료.\n";
    while (true) {
        std::cout << "> ";
        if (!std::getline(std::cin, line)) break;
        if (line == "exit" || line == "quit") break;

        auto tokens = tokenize(line);
        dispatcher.execute(tokens);
    }
}

} // namespace jsoncrud
