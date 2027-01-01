#pragma once
#include "../core/Repository.h"

namespace service {
    class HistoryService {
        const core::Repository& r;
    public:
        explicit HistoryService(const core::Repository& repo) : r(repo) {}
        std::string log() const;
        std::string show(const std::string& id) const;
        std::string search(const std::string& word) const;
    };
}
