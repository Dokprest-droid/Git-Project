#pragma once
#include "CommitService.h"

namespace service {
    class MergeService {
        core::Repository& r;
        core::IStorage& disk;
        WorkspaceService& work;
        CommitService& commits;
        string ancestor(string target, string source) const;
        string finish();
    public:
        MergeService(core::Repository& repo, core::IStorage& storage,
                     WorkspaceService& w, CommitService& c)
            : r(repo), disk(storage), work(w), commits(c) {}
        string merge(const string& name);
        string resolve(const string& path, const string& choice);
        void abort();
    };
}
