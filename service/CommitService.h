#pragma once
#include "WorkspaceService.h"

namespace service {
    class CommitService {
        core::Repository& r;
        core::IStorage& disk;
        WorkspaceService& work;
    public:
        CommitService(core::Repository& repo, core::IStorage& storage, WorkspaceService& workspace)
            : r(repo), disk(storage), work(workspace) {}
        void ready() const;
        string commit(const string& message, bool merging = false);
        string revert(const string& id);
    };
}
