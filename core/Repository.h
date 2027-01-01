#pragma once
#include "Commit.h"
#include "Branch.h"
#include "Config.h"
#include "RefTable.h"
#include "StagingArea.h"
#include "MergeState.h"
#include "../datastructures/BranchTree.h"
#include "../datastructures/BST.h"
namespace core {
struct Repository {
    std::string head = "main";
    bool detached = false;
    Config config;
    MergeState merge;
    StagingArea staging;
    RefTable refs;
    datastructures::BranchTree branches;
    datastructures::BST<std::string, Commit> commits;
    std::string headId() const { return detached ? head : refs.get(head); }
    const Commit& getCommit(const std::string& id) const {
        auto c = commits.find(id);
        if (!c) throw VcsException("Invalid commit id: " + id);
        return *c;
    }
    const Commit* current() const { return commits.find(headId()); }
};
}
