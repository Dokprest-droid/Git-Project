#pragma once
#include "../service/CommandService.h"
#include <iostream>
namespace view {
class ConsoleView {
    service::CommandService& commands;
public:
    explicit ConsoleView(service::CommandService& c) : commands(c) {}
    void run() {
        std::cout << "MyGit - type help for commands\n";
        bool done = false;
        std::string line;
        while (!done) {
            std::cout << commands.prompt() << std::flush;
            if (!std::getline(std::cin, line)) break;
            try { std::cout << commands.execute(line, done); }
            catch (const service::CommandError& e) { std::cout << "Error: " << e.what() << '\n'; }
            catch (const std::exception& e) { std::cout << "Error: " << e.what() << '\n'; }
        }
    }
};
}
