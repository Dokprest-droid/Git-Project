#pragma once
#include "../core/IStorage.h"

namespace service {
    using std::string;

    class WorkspaceService {
        core::Repository& r;
        core::IStorage& disk;
        void update(const string& path);
        void unstage(const string& path);
    public:
        WorkspaceService(core::Repository& repo, core::IStorage& storage) : r(repo), disk(storage) {}
        string status(bool checkOnly = false) const;
        string listFiles() const;
        void clean() const;
        void add(const string& path);
        void remove(const string& path);
        void restore(const string& path, bool staged);
        void stageVersion(const string& path, const core::TrackedFile* version);
        void clearStage();
        void checkout(const core::Files& oldFiles, const core::Files& target);
    };
}
