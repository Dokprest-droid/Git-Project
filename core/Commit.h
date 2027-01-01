#pragma once
#include "TrackedFile.h"
#include "../datastructures/AVLTree.h"
namespace core {
struct Commit {
    std::string hash, parentHash, authorName, authorEmail, message;
    long long timestamp = 0;
    datastructures::AVLTree<std::string, TrackedFile> files;
};
}
