#pragma once
#include "WorkspaceService.h"

namespace service {
    class BranchService {
        core::Repository& r;
        core::IStorage& disk;
        WorkspaceService& work;
    public:
        BranchService(core::Repository& repo, core::IStorage& storage, WorkspaceService& w)
            : r(repo), disk(storage), work(w) {}

        string list() const {
            string out;
            for (const auto& name : r.branches.listBranches())
                out += (name == r.branch ? "* " : "  ") + name + "\n";
            return out;
        }

        void create(const string& name) {
            core::require(!r.branch.empty() && !r.head().empty(), "Need a branch with a commit");
            core::require(core::validName(name) && !r.refs.contains(name), "Invalid or duplicate branch");
            core::Branch b{name, r.head(), r.branch, r.head()};
            r.setBranch(b);
            disk.saveRef(b);
        }

        void checkout(const string& target) {
            work.clean();
            core::require(r.commits.size() > 0, "No commits yet");
            bool named = r.refs.contains(target);
            string id = named ? r.refs.get(target) : target;
            core::require(named || !id.empty(), "Empty target");
            work.checkout(r.current(), r.files(id));
            r.branch = named ? target : "";
            r.detached = named ? "" : id;
            disk.saveHead(r);
        }
    };
}
