#include "CommandDispatcher.h"

#include <iostream>

namespace jsoncrud {

void CommandDispatcher::execute(const std::vector<std::string>& args) {
    if (args.empty()) return;
    std::cout << processor_.execute(args) << "\n";
}

} // namespace jsoncrud
