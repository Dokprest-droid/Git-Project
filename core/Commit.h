#pragma once
#include "../datastructures/AVLTree.h"
#include "../datastructures/MyArrayList.h"
#include <string>

namespace core {
    using std::string;
    using Paths = datastructures::MyArrayList<string>;

    struct TrackedFile {
        string path, hash, sourceCommitId;
    };
    using Files = datastructures::AVLTree<string, TrackedFile>;

    struct Commit {
        string hash, parentHash, author, email, message;
        long long timestamp = 0;
        Files files;
    };

    enum class Change { Added, Modified, Deleted };
    struct Entry {
        Change type;
        string hash;
    };
    using StagingArea = datastructures::AVLTree<string, Entry>;
}
