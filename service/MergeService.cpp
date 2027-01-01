#include "MergeService.h"
#include "../algorithms/DiffEngine.h"

namespace service {
    using namespace core;
    using algorithms::DiffEngine;

    string MergeService::ancestor(string target, string source) const {
        datastructures::MyHashMap<string, bool> seen;
        while (!target.empty()) {
            seen.put(target, true);
            target = r.get(target).parentHash;
        }
        while (!source.empty()) {
            if (seen.contains(source)) return source;
            source = r.get(source).parentHash;
        }
        throw VcsException("No common ancestor");
    }

    string MergeService::finish() {
        auto result = commits.commit("Merge branch '" + r.merge.source + "' into '" + r.branch + "'", true);
        r.merge = {};
        disk.saveMerge(r.merge);
        return result;
    }

    string MergeService::merge(const string& name) {
        commits.ready();
        work.clean();
        require(name != r.branch && r.refs.contains(name), "Invalid source branch");
        string tip = r.refs.get(name);
        string base = ancestor(r.head(), tip);
        if (base == tip) return "Already up to date\n";
        const Files& theirs = r.files(tip);
        const Files& ours = r.current();
        auto changes = DiffEngine::changes(r.files(base), theirs);
        r.merge = {name, base, tip, {}};
        string out;
        // Delete old paths first when a file becomes a directory.
        for (const auto& d : changes)
            if (d.sourceHash.empty() && DiffEngine::hash(ours, d.path) == d.baseHash)
                work.stageVersion(d.path, nullptr);
        for (const auto& d : changes) {
            const string& p = d.path;
            auto hash = DiffEngine::hash(ours, p);
            if (hash == d.sourceHash) continue;
            const auto* source = theirs.find(p);
            if (hash == d.baseHash) {
                if (source) work.stageVersion(p, source);
            } else {
                const auto* target = ours.find(p);
                disk.write(p, DiffEngine::conflict(target ? disk.content(*target) : "",
                                                   source ? disk.content(*source) : ""));
                r.merge.conflicts.add(p);
                out += "CONFLICT: " + p + "\n";
            }
        }
        disk.saveStage(r.stage);
        if (r.merge.conflicts.isEmpty()) return finish();
        disk.saveMerge(r.merge);
        return out + "Merge stopped. Use git conflict resolve or git merge --abort\n";
    }

    string MergeService::resolve(const string& path, const string& choice) {
        require(r.merge.active(), "No merge in progress");
        auto p = disk.relative(path);
        auto& pending = r.merge.conflicts;
        int i = 0;
        while (i < pending.size() && pending.get(i) != p) ++i;
        require(i < pending.size(), "File is not conflicted");
        if (choice == "manual") {
            auto data = disk.read(p);
            for (auto marker : {"<<<<<<<", "=======", ">>>>>>>"})
                require(data.find(marker) == string::npos, "Conflict markers remain");
            work.add(p);
        } else {
            require(choice == "ours" || choice == "theirs", "Choose ours, theirs or manual");
            const auto& files = choice == "ours" ? r.current() : r.files(r.merge.tip);
            work.stageVersion(p, files.find(p));
        }
        disk.saveStage(r.stage);
        pending.removeAt(i);
        if (pending.isEmpty()) return finish();
        disk.saveMerge(r.merge);
        return "Resolved: " + p + "\n";
    }

    void MergeService::abort() {
        require(r.merge.active(), "No merge in progress");
        auto removeNew = [&](const string& p) {
            if (!r.current().find(p)) disk.erase(p);
        };
        r.stage.forEach([&](const string& p, const Entry&) { removeNew(p); });
        for (auto& p : r.merge.conflicts) removeNew(p);
        work.checkout(r.current(), r.current());
        work.clearStage();
        r.merge = {};
        disk.saveMerge(r.merge);
    }
}
