#pragma once
#include "../core/Commit.h"

namespace algorithms {
    class Hasher {
        static std::string digest(const std::string& type, const std::string& bytes);
    public:
        static std::string blob(const std::string& bytes) { return digest("blob", bytes); }
        static std::string commit(const core::Commit& c);
    };
}
