#include "HistoryService.h"
#include "../datastructures/MyPriorityQueue.h"
#include "../algorithms/DiffEngine.h"
#include <ctime>

namespace service {
    using namespace core;

    static string describe(const Commit& c) {
        std::time_t seconds = c.timestamp / 1000;
        char date[32]{};
        auto time = std::gmtime(&seconds);
        if (time) std::strftime(date, sizeof date, "%Y-%m-%d %H:%M:%S UTC", time);
        return "commit " + c.hash + " " + c.author + " <" + c.email + "> " + date +
               "\n  " + c.message + "\n";
    }

    string HistoryService::log() const {
        string id = r.head(), text;
        if (id.empty()) return "No commits yet\n";
        if (!r.branch.empty()) {
            auto branch = r.branches.find(r.branch);
            while (branch && !id.empty()) {
                auto node = branch->commits.getTail();
                while (node && node->data != id) node = node->prev;
                bool found = node != nullptr;
                while (node) {
                    const auto& c = r.get(node->data);
                    text += describe(c);
                    id = c.parentHash;
                    node = node->prev;
                }
                // A parent can have no commits of its own.
                if (found) id = branch->forkCommitId;
                branch = branch->parent;
            }
        }
        int count = 0;
        while (!id.empty()) {
            require(count++ < r.commits.size(), "Circular history");
            const auto& c = r.get(id);
            text += describe(c);
            id = c.parentHash;
        }
        return text;
    }

    string HistoryService::show(const string& id) const {
        const auto& c = r.get(id);
        string text = describe(c) + "parent: " + c.parentHash + "\ntimestamp: " +
                      std::to_string(c.timestamp) + "\n";
        for (const auto& d : algorithms::DiffEngine::changes(r.files(c.parentHash), c.files))
            text += string(d.baseHash.empty() ? "A " : d.sourceHash.empty() ? "D " : "M ") + d.path + "\n";
        return text;
    }

    struct Match {
        const Commit* commit;
        int score;
        bool operator<(const Match& b) const {
            if (score != b.score) return score < b.score;
            return commit->timestamp < b.commit->timestamp;
        }
    };

    string HistoryService::search(const string& word) const {
        require(!word.empty(), "Empty search");
        datastructures::MyPriorityQueue<Match> matches;
        r.commits.forEach([&](const string&, const Commit& c) {
            int score = 0;
            for (size_t i = 0; i + word.size() <= c.message.size();) {
                if (c.message.compare(i, word.size(), word) == 0) {
                    ++score;
                    i += word.size();
                } else ++i;
            }
            if (score) matches.push({&c, score});
        });
        string out;
        while (!matches.isEmpty()) {
            auto m = matches.pop();
            out += "score " + std::to_string(m.score) + " " + describe(*m.commit);
        }
        return out.empty() ? "No matches\n" : out;
    }
}
