#pragma once
#include "../datastructures/AVLTree.h"
#include <string>
namespace core {
enum class ChangeType { ADDED, MODIFIED, DELETED };
struct StageEntry {
    std::string path, hash;
    ChangeType type = ChangeType::ADDED;
};
using StagingArea = datastructures::AVLTree<std::string, StageEntry>;
inline std::string changeName(ChangeType type) {
    if (type == ChangeType::ADDED) return "new";
    if (type == ChangeType::MODIFIED) return "modified";
    return "deleted";
}
}
