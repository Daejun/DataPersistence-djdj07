#include <string>
#include <vector>

#include "CommandDispatcher.h"
#include "Repl.h"

int main(int argc, char** argv) {
    if (argc > 1) {
        jsoncrud::CommandDispatcher dispatcher;
        std::vector<std::string> args(argv + 1, argv + argc);
        dispatcher.execute(args);
        return 0;
    }

    jsoncrud::Repl repl;
    repl.run();
    return 0;
}
