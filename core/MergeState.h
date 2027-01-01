#pragma once
#include "../datastructures/MyArrayList.h"
#include <string>
namespace core {
struct Conflict { std::string path; };
struct MergeState {
    std::string sourceBranch, baseId, sourceId;
    datastructures::MyArrayList<Conflict> conflicts;
    bool active() const { return !sourceBranch.empty(); }
};
}
