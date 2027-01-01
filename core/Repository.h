#pragma once
#include "Commit.h"
#include "../datastructures/BST.h"
#include "../datastructures/BranchTree.h"
#include "../datastructures/MyHashMap.h"

namespace core {
    struct Branch {
        string name, tip, parent, fork;
    };
    struct Config {
        string name, email, remote;
    };
    struct MergeState {
        string source, base, tip;
        Paths conflicts;
        bool active() const { return !source.empty(); }
    };
    struct PullRequest {
        string id, source, target, title, status;
    };
    using Requests = datastructures::MyArrayList<PullRequest>;
    using RefTable = datastructures::MyHashMap<string, string>;

    inline bool validName(const string& name) {
        if (name.empty()) return false;
        for (char c : name) {
            if (!(c >= 'A' && c <= 'Z') && !(c >= 'a' && c <= 'z') &&
                !(c >= '0' && c <= '9') && c != '-' && c != '_')
                return false;
        }
        return true;
    }

    struct Repository {
        Config config;
        MergeState merge;
        StagingArea stage;
        datastructures::BST<string, Commit> commits;
        datastructures::BranchTree branches;
        RefTable refs;
        string branch = "main", detached;
        Files empty;

        string head() const {
            return branch.empty() ? detached : refs.get(branch);
        }
        const Commit& get(const string& id) const {
            auto c = commits.find(id);
            require(c, "Unknown commit: " + id);
            return *c;
        }
        const Files& files(const string& id) const {
            return id.empty() ? empty : get(id).files;
        }
        const Files& current() const { return files(head()); }

        Branch ref(const string& name) const {
            auto node = branches.find(name);
            require(node, "Unknown branch: " + name);
            return {name, refs.get(name), node->parent ? node->parent->name : "", node->forkCommitId};
        }

        // Recreate only the part of the list after the fork.
        void setBranch(const Branch& b) {
            require(validName(b.name), "Invalid branch name");
            auto node = branches.find(b.name);
            if (!node) {
                branches.addBranch(b.name, b.parent, b.fork);
                node = branches.find(b.name);
            }
            Paths reverse;
            for (string id = b.tip; id != b.fork; id = get(id).parentHash) {
                require(!id.empty() && reverse.size() < commits.size(), "Invalid branch history");
                reverse.add(id);
            }
            node->commits.clear();
            for (int i = reverse.size() - 1; i >= 0; --i)
                node->commits.add(reverse.get(i));
            refs.put(b.name, b.tip);
        }

        void reset() {
            config = {};
            merge = {};
            stage.clear();
            commits.clear();
            branches.clear();
            branches.initialize();
            refs.clear();
            refs.put("main", "");
            branch = "main";
            detached.clear();
        }
    };
}
