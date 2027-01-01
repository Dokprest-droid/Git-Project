#include "RepositoryStorage.h"

namespace storage {
    using namespace core;
    const string commits = ".mygit/commits/", heads = ".mygit/refs/heads/";
    const string indexPath = ".mygit/staging/index", mergePath = ".mygit/MERGE_STATE";
    const string prPath = ".mygit/pull-requests/";

    class Lines {
        string data;
        size_t pos = 0;
    public:
        explicit Lines(const string& text) : data(text) {}
        bool more() const { return pos < data.size(); }
        string next() {
            size_t end = pos;
            while (end < data.size() && data[end] != '\n') ++end;
            if (end == data.size()) throw StorageException("Incomplete metadata");
            auto field = data.substr(pos, end - pos);
            pos = end + 1;
            return field;
        }
    };

    static void checkId(const string& id) {
        if (id.size() != 40 || id.find_first_not_of("0123456789abcdef") != string::npos)
            throw StorageException("Invalid stored object id");
    }

    void RepositoryStorage::initialize() {
        require(!exists(), "Already initialized");
        disk.create(commits);
        disk.create(heads);
        disk.create(".mygit/staging");
        saveRef({"main", "", "", ""});
        disk.write(".mygit/HEAD", "ref: main\n");
        saveConfig({});
        disk.write(indexPath, "");
    }

    void RepositoryStorage::saveConfig(const Config& c) {
        disk.write(".mygit/config", c.name + "\n" + c.email + "\n" + c.remote + "\n");
    }
    void RepositoryStorage::saveHead(const Repository& r) {
        disk.write(".mygit/HEAD", (r.branch.empty() ? r.detached : "ref: " + r.branch) + "\n");
    }
    void RepositoryStorage::saveRef(const Branch& b) {
        require(validName(b.name), "Invalid branch");
        disk.write(heads + b.name, b.tip + "\n" + b.parent + "\n" + b.fork + "\n");
    }
    void RepositoryStorage::saveStage(const StagingArea& area) {
        string text;
        area.forEach([&](const string& path, const Entry& e) {
            text += path + "\n" + (e.type == Change::Added ? "ADDED" :
                    e.type == Change::Deleted ? "DELETED" : "MODIFIED") + "\n" + e.hash + "\n";
        });
        disk.write(indexPath, text);
    }
    void RepositoryStorage::saveMerge(const MergeState& m) {
        if (!m.active()) return disk.erase(mergePath);
        string text = m.source + "\n" + m.base + "\n" + m.tip + "\n";
        for (const auto& p : m.conflicts) text += p + "\n";
        disk.write(mergePath, text);
    }

    string RepositoryStorage::content(const TrackedFile& f) const {
        checkId(f.sourceCommitId);
        return disk.read(commits + f.sourceCommitId + "/files/" + relative(f.path));
    }

    void RepositoryStorage::saveCommit(const Commit& c, const IStorage& from) {
        checkId(c.hash);
        const string dir = commits + c.hash + "/";
        disk.create(dir + "files");
        string text = c.parentHash + "\n" + c.author + "\n" + c.email + "\n" +
                      std::to_string(c.timestamp) + "\n" + c.message + "\n";
        c.files.forEach([&](const string& p, const TrackedFile& f) {
            text += p + "\n" + f.hash + "\n" + f.sourceCommitId + "\n";
            if (f.sourceCommitId == c.hash)
                disk.write(dir + "files/" + relative(p), this == &from ? staged(p) : from.content(f));
        });
        disk.write(dir + "meta", text);
    }

    Commit RepositoryStorage::loadCommit(const string& id) const {
        checkId(id);
        Lines in(disk.read(commits + id + "/meta"));
        Commit c;
        c.hash = id;
        c.parentHash = in.next();
        c.author = in.next();
        c.email = in.next();
        try { c.timestamp = std::stoll(in.next()); }
        catch (const std::exception&) { throw StorageException("Invalid timestamp"); }
        c.message = in.next();
        while (in.more()) {
            TrackedFile file{relative(in.next()), in.next(), in.next()};
            checkId(file.hash);
            checkId(file.sourceCommitId);
            c.files.put(file.path, file);
        }
        return c;
    }

    void RepositoryStorage::loadBranches(Repository& r) const {
        datastructures::MyArrayList<Branch> pending;
        for (const auto& name : disk.list(heads)) {
            require(validName(name), "Invalid stored branch");
            Lines in(disk.read(heads + name));
            Branch b{name, in.next(), in.next(), in.next()};
            if (name == "main") r.setBranch(b);
            else pending.add(b);
        }
        while (!pending.isEmpty()) {
            int before = pending.size();
            for (int i = before - 1; i >= 0; --i) {
                auto& b = pending.get(i);
                if (r.refs.contains(b.parent)) {
                    r.setBranch(b);
                    pending.removeAt(i);
                }
            }
            require(before != pending.size(), "Missing or circular branch parent");
        }
    }

    void RepositoryStorage::load(Repository& r) const {
        r.reset();
        for (const auto& id : disk.list(commits))
            if (disk.regular(commits + id + "/meta")) r.commits.insert(id, loadCommit(id));
        loadBranches(r);
        Lines head(disk.read(".mygit/HEAD"));
        auto ref = head.next();
        if (ref.substr(0, 5) == "ref: ") r.branch = ref.substr(5);
        else { r.branch.clear(); r.detached = ref; }
        r.current();
        Lines config(disk.read(".mygit/config"));
        r.config = {config.next(), config.next(), config.next()};
        Lines entries(disk.read(indexPath));
        while (entries.more()) {
            auto path = relative(entries.next());
            auto kind = entries.next();
            require(kind == "ADDED" || kind == "MODIFIED" || kind == "DELETED", "Invalid stage");
            r.stage.put(path, {kind == "ADDED" ? Change::Added :
                kind == "MODIFIED" ? Change::Modified : Change::Deleted, entries.next()});
        }
        if (disk.exists(mergePath)) {
            Lines in(disk.read(mergePath));
            r.merge.source = in.next();
            r.merge.base = in.next();
            r.merge.tip = in.next();
            while (in.more()) r.merge.conflicts.add(relative(in.next()));
        }
    }

    Requests RepositoryStorage::requests() const {
        Requests result;
        for (const auto& id : disk.list(prPath)) {
            require(!id.empty() && id.find_first_not_of("0123456789") == string::npos, "Invalid PR id");
            Lines in(disk.read(prPath + id));
            result.add({id, in.next(), in.next(), in.next(), in.next()});
        }
        return result;
    }
    void RepositoryStorage::saveRequest(const PullRequest& p) {
        disk.write(prPath + p.id, p.source + "\n" + p.target + "\n" + p.title + "\n" + p.status + "\n");
    }
}
