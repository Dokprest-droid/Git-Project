#pragma once
#include <string>
namespace core {
struct TrackedFile {
    std::string path, hash, sourceCommitId;
};
}
