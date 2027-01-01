#pragma once
#include "../core/Commit.h"

namespace algorithms {
    struct Difference {
        std::string path, baseHash, sourceHash;
    };

    class DiffEngine {
    public:
        static std::string hash(const core::Files& files, const std::string& p) {
            auto file = files.find(p);
            return file ? file->hash : "";
        }

        static datastructures::MyArrayList<Difference> changes(
                const core::Files& base, const core::Files& source) {
            datastructures::MyArrayList<Difference> result;
            source.forEach([&](const auto& p, const auto& file) {
                auto old = hash(base, p);
                if (old != file.hash) result.add({p, old, file.hash});
            });
            base.forEach([&](const auto& p, const auto& file) {
                if (!source.find(p)) result.add({p, file.hash, ""});
            });
            return result;
        }

        static std::string conflict(std::string ours, std::string theirs) {
            if (!ours.empty() && ours.back() != '\n') ours += '\n';
            if (!theirs.empty() && theirs.back() != '\n') theirs += '\n';
            return "<<<<<<< ours\n" + ours + "=======\n" + theirs + ">>>>>>> theirs\n";
        }
    };
}
