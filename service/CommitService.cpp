#include "CommitService.h"
#include "../algorithms/Hasher.h"
#include "../algorithms/DiffEngine.h"
#include <chrono>

namespace service {
    using namespace core;
    using algorithms::Hasher;
    using algorithms::DiffEngine;

    void CommitService::ready() const {
        require(!r.branch.empty(), "Detached HEAD");
        require(!r.config.name.empty(), "Register an author first");
    }

    string CommitService::commit(const string& message, bool merging) {
        ready();
        require(!r.merge.active() || merging, "Merge in progress");
        require(merging || r.stage.size(), "Nothing staged");
        require(!message.empty(), "Empty commit message");
        Commit c;
        c.author = r.config.name;
        c.email = r.config.email;
        c.message = message;
        c.parentHash = r.head();
        c.files = r.current();
        Paths changed;
        r.stage.forEach([&](const string& p, const Entry& e) {
            if (e.type == Change::Deleted) c.files.remove(p);
            else {
                require(Hasher::blob(disk.staged(p)) == e.hash, "Damaged staged file: " + p);
                c.files.put(p, {p, e.hash, ""});
                changed.add(p);
            }
        });
        using namespace std::chrono;
        c.timestamp = duration_cast<milliseconds>(system_clock::now().time_since_epoch()).count();
        if (!c.parentHash.empty() && c.timestamp <= r.get(c.parentHash).timestamp)
            c.timestamp = r.get(c.parentHash).timestamp + 1;
        do {
            c.hash = Hasher::commit(c);
            if (!r.commits.find(c.hash)) break;
            ++c.timestamp;
        } while (true);
        for (const auto& p : changed) c.files.find(p)->sourceCommitId = c.hash;

        disk.saveCommit(c, disk);
        r.commits.insert(c.hash, c);
        r.branches.addCommit(r.branch, c.hash);
        r.refs.put(r.branch, c.hash);
        disk.saveRef(r.ref(r.branch));
        work.clearStage();
        return "[" + r.branch + " " + c.hash + "] " + message + "\n";
    }

    string CommitService::revert(const string& id) {
        ready();
        work.clean();
        const auto& c = r.get(id);
        auto cursor = r.head();
        while (!cursor.empty() && cursor != id) cursor = r.get(cursor).parentHash;
        require(cursor == id, "Commit is not an ancestor");
        const auto& parent = r.files(c.parentHash);
        auto changes = DiffEngine::changes(parent, c.files);
        // Inspect every later commit, even if a changed file was restored afterward.
        for (string later = r.head(); later != id; later = r.get(later).parentHash) {
            for (const auto& d : changes)
                require(DiffEngine::hash(r.files(later), d.path) == d.sourceHash,
                        "Later change prevents revert: " + d.path);
        }
        for (const auto& d : changes)
            if (d.baseHash.empty()) work.stageVersion(d.path, nullptr);
        for (const auto& d : changes)
            if (!d.baseHash.empty()) work.stageVersion(d.path, parent.find(d.path));
        disk.saveStage(r.stage);
        return commit("Revert \"" + c.message + "\"", true);
    }
}
