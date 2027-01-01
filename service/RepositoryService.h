#pragma once
#include "../core/IStorage.h"
#include <memory>

namespace service {
    using Error = core::VcsException;

    class RepositoryService {
        const core::StorageFactory& factory;
        std::unique_ptr<core::IStorage> disk;
        core::Repository repo;
        bool loaded = false;
        void open(const std::string& path);
        std::string dispatch(const core::Paths& args);
    public:
        RepositoryService(const core::StorageFactory& f, const std::string& path) : factory(f) {
            open(path);
        }
        std::string execute(const std::string& line);
    };
}
