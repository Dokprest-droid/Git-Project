#pragma once
#include "WorkspaceService.h"

namespace service {
    class RemoteService {
        core::Repository& r;
        core::IStorage& disk;
        const core::StorageFactory& factory;
        WorkspaceService& work;
        core::IStorage* remote() const;
    public:
        RemoteService(core::Repository& repo, core::IStorage& storage,
                      const core::StorageFactory& f, WorkspaceService& w)
            : r(repo), disk(storage), factory(f), work(w) {}
        void configure(const string& path);
        string clone(const string& path, const string& destination);
        void push(const string& name);
        void pull(const string& name);
        string request(const core::Paths& args);
    };
}
