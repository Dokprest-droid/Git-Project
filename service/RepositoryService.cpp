#include "RepositoryService.h"
#include "BranchService.h"
#include "HistoryService.h"
#include "MergeService.h"
#include "RemoteService.h"

namespace service {
    using namespace core;

    static const char* usage = R"(help | exit
git init
git register "name" email
git add <file|folder|.>
git rm <file>
git ls-files
git status
git restore [--staged] <file>
git commit -m "message"
git log
git show <commit_id>
git search "keyword"
git branch [name]
git checkout <branch|commit_id>
git merge <branch|--abort>
git conflict resolve <file> --use <ours|theirs|manual>
git revert <commit_id>
git remote <remote_path>
git clone <remote_path> <local_path>
git push <branch>
git pull <branch>
git pull-request <source> <target> -m "title"
git pull-request --list
git pull-request --accept <id>
git pull-request --reject <id>
)";

    static Paths parse(const string& line) {
        Paths result;
        string token;
        bool quoted = false, started = false;
        for (char c : line) {
            require(c != '\0' && c != '\r' && c != '\n', "Invalid input character");
            if (c == '"') {
                quoted = !quoted;
                started = true;
            } else if (!quoted && (c == ' ' || c == '\t')) {
                if (started) result.add(token);
                started = false;
                token.clear();
            } else {
                token += c;
                started = true;
            }
        }
        require(!quoted, "Unclosed quote");
        if (started) result.add(token);
        return result;
    }

    void RepositoryService::open(const string& path) {
        disk.reset(factory.open(path));
        loaded = false;
    }

    string RepositoryService::execute(const string& line) {
        try {
            auto a = parse(line);
            if (!a.size()) return "";
            if (a.size() == 1 && a.get(0) == "help") return usage;
            require(a.size() >= 2 && a.get(0) == "git", "Expected git command. Type help");
            return dispatch(a);
        } catch (const Error&) {
            loaded = false;
            throw;
        } catch (const std::exception& e) {
            loaded = false;
            throw Error(e.what());
        }
    }

    string RepositoryService::dispatch(const Paths& a) {
        const int n = a.size();
        const auto& cmd = a.get(1);
        WorkspaceService work(repo, *disk);
        RemoteService remote(repo, *disk, factory, work);
        if (cmd == "init" && n == 2) {
            disk->initialize();
            repo.reset();
            loaded = true;
            return "Initialized empty repository in " + disk->root() + "/.mygit\n";
        }
        if (cmd == "clone" && n == 4) {
            string target = remote.clone(a.get(2), a.get(3));
            open(target);
            return "Cloned into " + target + "\n";
        }
        require(disk->exists(), "Not initialized. Run git init or git clone");
        if (!loaded) {
            disk->load(repo);
            loaded = true;
        }

        BranchService branches(repo, *disk, work);
        CommitService commits(repo, *disk, work);
        HistoryService history(repo);
        MergeService merges(repo, *disk, work, commits);
        if (repo.merge.active() && (cmd == "push" || cmd == "checkout" || cmd == "commit" ||
            (cmd == "merge" && !(n == 3 && a.get(2) == "--abort")))) {
            string message = "Merge in progress. Resolve:";
            for (const auto& p : repo.merge.conflicts) message += " " + p;
            throw Error(message);
        }
        if (repo.branch.empty() && cmd != "checkout" && cmd != "status" && cmd != "ls-files" &&
            cmd != "show" && cmd != "log" && cmd != "search" && !(cmd == "branch" && n == 2))
            throw Error("Detached HEAD is read-only");
        if (cmd == "register" && n == 4) {
            require(!a.get(2).empty() && a.get(3).find('@') != string::npos, "Invalid name or email");
            repo.config.name = a.get(2);
            repo.config.email = a.get(3);
            disk->saveConfig(repo.config);
        } else if (cmd == "status" && n == 2) return work.status();
        else if (cmd == "ls-files" && n == 2) return work.listFiles();
        else if (cmd == "add" && n == 3) work.add(a.get(2));
        else if (cmd == "rm" && n == 3) work.remove(a.get(2));
        else if (cmd == "restore" && n == 3) work.restore(a.get(2), false);
        else if (cmd == "restore" && n == 4 && a.get(2) == "--staged") work.restore(a.get(3), true);
        else if (cmd == "commit" && n == 4 && a.get(2) == "-m") return commits.commit(a.get(3));
        else if (cmd == "log" && n == 2) return history.log();
        else if (cmd == "show" && n == 3) return history.show(a.get(2));
        else if (cmd == "search" && n == 3) return history.search(a.get(2));
        else if (cmd == "branch" && n == 2) return branches.list();
        else if (cmd == "branch" && n == 3) branches.create(a.get(2));
        else if (cmd == "checkout" && n == 3) branches.checkout(a.get(2));
        else if (cmd == "merge" && n == 3 && a.get(2) == "--abort") merges.abort();
        else if (cmd == "merge" && n == 3) return merges.merge(a.get(2));
        else if (cmd == "conflict" && n == 6 && a.get(2) == "resolve" && a.get(4) == "--use")
            return merges.resolve(a.get(3), a.get(5));
        else if (cmd == "revert" && n == 3) return commits.revert(a.get(2));
        else if (cmd == "remote" && n == 3) remote.configure(a.get(2));
        else if (cmd == "push" && n == 3) remote.push(a.get(2));
        else if (cmd == "pull" && n == 3) remote.pull(a.get(2));
        else if (cmd == "pull-request") return remote.request(a);
        else throw Error("Unknown command or invalid syntax. Type help");
        return "OK\n";
    }
}
