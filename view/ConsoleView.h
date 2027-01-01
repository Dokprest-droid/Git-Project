#pragma once
#include "../service/RepositoryService.h"
#include <iostream>

namespace view {
    class ConsoleView {
    public:
        void run(service::RepositoryService& service) {
            std::string line;
            while (std::cout << "> " && std::getline(std::cin, line)) {
                if (!line.empty() && line.back() == '\r') line.pop_back();
                if (line == "exit") break;
                try {
                    std::cout << service.execute(line);
                } catch (const service::Error& e) {
                    std::cout << "Error: " << e.what() << '\n';
                }
            }
        }
    };
}
