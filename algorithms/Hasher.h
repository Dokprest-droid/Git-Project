#pragma once
#include <string>
namespace algorithms {
class Hasher {
public:
    static std::string hash(const std::string& type, const std::string& content);
};
}
