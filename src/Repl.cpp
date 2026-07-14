#include "Repl.h"

#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "CommandDispatcher.h"

namespace jsoncrud {

namespace {

std::vector<std::string> tokenize(const std::string& line) {
    std::vector<std::string> tokens;
    std::istringstream iss(line);

    std::string command;
    iss >> command;
    if (command.empty()) return tokens;
    tokens.push_back(command);

    std::string arg;
    iss >> arg;
    if (!arg.empty()) {
        tokens.push_back(arg);

        std::string rest;
        std::getline(iss, rest);
        size_t start = rest.find_first_not_of(" \t");
        if (start != std::string::npos) {
            tokens.push_back(rest.substr(start));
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
