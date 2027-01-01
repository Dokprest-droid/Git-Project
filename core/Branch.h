#pragma once
#include <string>
namespace core {
struct Branch { std::string name, tip, parentName, forkCommitId; };
}
