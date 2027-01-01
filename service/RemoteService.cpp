#include "RemoteService.h"
#include <memory>

namespace service {
    using namespace core;

    static bool ancestor(const Repository& r, string tip, const string& old) {
        while (!tip.empty() && tip != old) tip = r.get(tip).parentHash;
        return tip == old;
    }

    static void copyCommits(const Repository& source, const IStorage& from, Repository& dest,
                            IStorage& to, string id) {
        Paths missing;
        while (!id.empty() && !dest.commits.find(id)) {
            missing.add(id);
            id = source.get(id).parentHash;
        }
        // Oldest first, so every sourceCommitId already exists when needed.
        for (int i = missing.size() - 1; i >= 0; --i) {
            const auto& c = source.get(missing.get(i));
            to.saveCommit(c, from);
            dest.commits.insert(c.hash, c);
        }
    }

    static void copyRef(const Repository& source, Repository& dest, IStorage& to, Branch b) {
        if (!b.parent.empty() && !dest.refs.contains(b.parent)) {
            auto parent = source.ref(b.parent);
            parent.tip = b.fork;
            copyRef(source, dest, to, parent);
        }
        if (dest.refs.contains(b.name)) {
            auto old = dest.ref(b.name);
            require(b.parent == old.parent && b.fork == old.fork, "Branch origins differ");
        }
        dest.setBranch(b);
        to.saveRef(b);
    }

    IStorage* RemoteService::remote() const {
        require(!r.config.remote.empty(), "Set a remote first");
        return factory.open(disk.remotePath(r.config.remote));
    }

    void RemoteService::configure(const string& path) {
        r.config.remote = disk.remotePath(path);
        disk.saveConfig(r.config);
    }

    string RemoteService::clone(const string& path, const string& destination) {
        std::unique_ptr<IStorage> source(factory.open(disk.remotePath(path)));
        std::unique_ptr<IStorage> target(factory.open(disk.clonePath(destination)));
        require(source->exists(), "Remote not initialized");
        require(target->empty(), "Clone destination must be empty");
        Repository from, to;
        source->load(from);
        target->initialize();
        target->load(to);
        from.commits.forEach([&](const string& id, const Commit&) {
            copyCommits(from, *source, to, *target, id);
        });
        for (const auto& name : from.branches.listBranches())
            copyRef(from, to, *target, from.ref(name));
        to.config.remote = source->root();
        target->saveConfig(to.config);
        WorkspaceService(to, *target).checkout(to.empty, to.current());
        return target->root();
    }

    void RemoteService::push(const string& name) {
        require(!r.merge.active(), "Merge in progress");
        auto b = r.ref(name);
        require(!b.tip.empty(), "No commits yet");
        std::unique_ptr<IStorage> target(remote());
        if (!target->exists()) {
            require(target->empty(), "Remote directory must be empty");
            target->initialize();
        }
        Repository dest;
        target->load(dest);
        if (dest.refs.contains(name))
            require(ancestor(r, b.tip, dest.refs.get(name)), "Remote has changes. Push rejected");
        copyCommits(r, disk, dest, *target, b.tip);
        copyRef(r, dest, *target, b);
    }

    void RemoteService::pull(const string& name) {
        work.clean();
        std::unique_ptr<IStorage> source(remote());
        require(source->exists(), "Remote not initialized");
        Repository from;
        source->load(from);
        auto b = from.ref(name);
        if (r.refs.contains(name))
            require(ancestor(from, b.tip, r.refs.get(name)), "Local commits not pushed");
        const auto& old = r.current();
        copyCommits(from, *source, r, disk, b.tip);
        copyRef(from, r, disk, b);
        if (r.branch == name) work.checkout(old, r.current());
    }

    string RemoteService::request(const Paths& a) {
        std::unique_ptr<IStorage> store(remote());
        require(store->exists(), "Remote not initialized");
        Repository repo;
        store->load(repo);
        auto all = store->requests();
        auto fastForward = [&](const string& src, const string& dst) {
            require(src != dst && repo.refs.contains(src) && repo.refs.contains(dst),
                    "Push two different branches first");
            auto from = repo.refs.get(src);
            auto to = repo.refs.get(dst);
            require(!to.empty() && !from.empty() && ancestor(repo, from, to), "Fast-forward required");
        };
        if (a.size() == 3 && a.get(2) == "--list") {
            string out;
            for (const auto& pr : all)
                out += "#" + pr.id + " " + pr.title + " " + pr.source + " -> " +
                       pr.target + " " + pr.status + "\n";
            return out.empty() ? "No requests\n" : out;
        }
        if (a.size() == 4 && (a.get(2) == "--accept" || a.get(2) == "--reject")) {
            for (auto pr : all) {
                if (pr.id != a.get(3)) continue;
                require(pr.status == "OPEN", "Request closed");
                if (a.get(2) == "--accept") {
                    fastForward(pr.source, pr.target);
                    auto b = repo.ref(pr.target);
                    b.tip = repo.refs.get(pr.source);
                    store->saveRef(b);
                    pr.status = "MERGED";
                } else pr.status = "REJECTED";
                store->saveRequest(pr);
                return pr.status + "\n";
            }
            throw VcsException("Unknown request");
        }
        require(a.size() == 6 && a.get(4) == "-m" && !a.get(5).empty(), "Invalid pull-request syntax");
        for (const auto& pr : all) require(pr.status != "OPEN", "An open request exists");
        fastForward(a.get(2), a.get(3));
        string id = std::to_string(all.size() + 1);
        store->saveRequest({id, a.get(2), a.get(3), a.get(5), "OPEN"});
        return "OPEN #" + id + "\n";
    }
}
