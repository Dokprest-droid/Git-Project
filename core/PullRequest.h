#pragma once
#include <string>
namespace core {
struct PullRequest { int id=0; std::string source, target, title, status; };
}
