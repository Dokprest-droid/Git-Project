#include "storage/RepositoryStorage.h"
#include "view/ConsoleView.h"

int main(int argc, char** argv) {
    try {
        if (argc > 2) throw service::Error("Usage: mygit [directory]");
        storage::Factory factory;
        service::RepositoryService app(factory, argc == 2 ? argv[1] : ".");
        view::ConsoleView().run(app);
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << '\n';
        return 1;
    }
}
