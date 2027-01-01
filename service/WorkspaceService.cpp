#include "WorkspaceService.h"
#include "../algorithms/Hasher.h"

namespace service {
    using namespace core;
    using algorithms::Hasher;

    static bool matches(const string& p, const string& prefix) {
        return prefix == "." || p == prefix || p.substr(0, prefix.size() + 1) == prefix + "/";
    }

    static string group(const string& name, const Paths& items) {
        if (items.isEmpty()) return "";
        string out = name + ":\n";
        for (auto& item : items) out += "  " + item + "\n";
        return out;
    }

    string WorkspaceService::status(bool checkOnly) const {
        Paths staged, modified, deleted, untracked;
        const auto& files = r.current();
        auto check = [&](const string& p, const string& hash) {
            if (!disk.hasFile(p)) deleted.add(p);
            else if (Hasher::blob(disk.read(p)) != hash) modified.add(p);
        };
        r.stage.forEach([&](const string& p, const Entry& entry) {
            string label = entry.type == Change::Deleted ? "deleted" :
                           entry.type == Change::Added ? "new" : "modified";
            staged.add(label + ": " + p);
            if (entry.type != Change::Deleted) check(p, entry.hash);
        });
        files.forEach([&](const string& p, const TrackedFile& file) {
            if (!r.stage.find(p)) check(p, file.hash);
        });
        for (const auto& p : disk.paths()) {
            auto entry = r.stage.find(p);
            if (entry ? entry->type == Change::Deleted : !files.find(p)) untracked.add(p);
        }
        string out = group("Staged", staged) + group("Modified", modified) +
                     group("Deleted", deleted) + group("Untracked", untracked);
        if (checkOnly) return out;
        string head = r.branch.empty() ? "Detached HEAD " + r.head() : "On branch " + r.branch;
        if (r.merge.active()) head += "\nMerging " + r.merge.source + "\n" + group("Conflicts", r.merge.conflicts);
        return head + "\n" + (out.empty() ? "Working area clean\n" : out);
    }

    void WorkspaceService::clean() const {
        require(!r.merge.active(), "Merge in progress");
        require(status(true).empty(), "Working area or staging is not clean");
    }

    string WorkspaceService::listFiles() const {
        Paths names;
        const auto& files = r.current();
        files.forEach([&](const string& p, const auto&) {
            auto e = r.stage.find(p);
            if (!e || e->type != Change::Deleted) names.add(p);
        });
        r.stage.forEach([&](const string& p, const Entry& e) {
            if (e.type == Change::Added) names.add(p);
        });
        string out;
        for (const auto& p : names) out += p + "\n";
        return out;
    }

    void WorkspaceService::unstage(const string& p) {
        disk.unstage(p);
        r.stage.remove(p);
    }

    void WorkspaceService::update(const string& p) {
        const auto* old = r.current().find(p);
        if (!disk.hasFile(p)) {
            unstage(p);
            if (old) r.stage.put(p, {Change::Deleted, ""});
            return;
        }
        auto data = disk.read(p);
        auto hash = Hasher::blob(data);
        if (old && old->hash == hash) return unstage(p);
        disk.stage(p, data);
        r.stage.put(p, {old ? Change::Modified : Change::Added, hash});
    }

    void WorkspaceService::add(const string& path) {
        auto prefix = disk.relative(path);
        auto paths = disk.paths(prefix);
        Paths missing;
        auto inspect = [&](const string& p, const auto&) {
            if (matches(p, prefix) && !disk.hasFile(p)) missing.add(p);
        };
        r.current().forEach(inspect);
        r.stage.forEach(inspect);
        require(prefix == "." || paths.size() || missing.size(), "No matching files");
        for (const auto& p : missing) update(p);
        for (const auto& p : paths) update(p);
        disk.saveStage(r.stage);
    }

    void WorkspaceService::remove(const string& path) {
        auto p = disk.relative(path);
        require(r.stage.find(p) || r.current().find(p), "File is not tracked");
        disk.erase(p);
        update(p);
        disk.saveStage(r.stage);
    }

    void WorkspaceService::restore(const string& path, bool staged) {
        auto p = disk.relative(path);
        auto entry = r.stage.find(p);
        if (staged) {
            require(entry, "File is not staged");
            unstage(p);
            disk.saveStage(r.stage);
        } else if (entry) {
            if (entry->type == Change::Deleted) disk.erase(p);
            else disk.write(p, disk.staged(p));
        } else {
            auto old = r.current().find(p);
            require(old, "File is not tracked");
            disk.write(p, disk.content(*old));
        }
    }

    void WorkspaceService::stageVersion(const string& p, const TrackedFile* file) {
        if (file) disk.write(p, disk.content(*file));
        else disk.erase(p);
        update(p);
    }

    void WorkspaceService::clearStage() {
        r.stage.forEach([&](const string& p, const Entry&) { disk.unstage(p); });
        r.stage.clear();
        disk.saveStage(r.stage);
    }

    void WorkspaceService::checkout(const Files& oldFiles, const Files& target) {
        // Read all sources before removing anything from the current checkout.
        datastructures::AVLTree<string, string> data;
        target.forEach([&](const string& p, const TrackedFile& file) {
            auto bytes = disk.content(file);
            require(Hasher::blob(bytes) == file.hash, "Damaged file: " + p);
            data.put(p, bytes);
        });
        oldFiles.forEach([&](const string& p, const auto&) {
            if (!target.find(p)) disk.erase(p);
        });
        data.forEach([&](const string& p, const string& bytes) { disk.write(p, bytes); });
    }
}
