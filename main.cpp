#include "storage/RepositoryStorage.h"
#include "view/ConsoleView.h"

int main(int argc, char* argv[]) {
    try {
        if (argc > 2) throw core::VcsException("Usage: mygit [working-directory]");
        storage::RepositoryStorage disk(argc == 2 ? argv[1] : ".");
        service::CommandService commands(disk);
        view::ConsoleView console(commands);
        console.run();
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << '\n';
        return 1;
    }
    return 0;
}
