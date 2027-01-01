#pragma once
#include "RepositoryService.h"
#include "BranchService.h"
#include "CommitService.h"
#include "HistoryService.h"
#include "MergeService.h"
#include "RemoteService.h"
#include "FileService.h"
#include <climits>
#include <cctype>

namespace service {
class CommandService {
    core::Repository repo;
    storage::IRepositoryStorage& disk;
    RepositoryService repository;
    WorkspaceService workspace;
    CommitService commits;
    HistoryService history;
    BranchService branches;
    MergeService merges;
    RemoteService remote;
    FileService files;
    using Args = datastructures::MyArrayList<std::string>;

    static Args parse(const std::string& line) {
        Args args;
        std::string word;
        bool quoted = false, started = false;
        for (char c : line) {
            if (c == '"') { quoted = !quoted; started = true; }
            else if (!quoted && std::isspace(static_cast<unsigned char>(c))) {
                if (started) { args.add(word); word.clear(); started = false; }
            } else { word += c; started = true; }
        }
        if (quoted) throw core::VcsException("Unclosed quotation mark");
        if (started) args.add(word);
        return args;
    }
    static int requestId(const std::string& text) {
        int id = 0;
        for (char c : text) {
            if (c < '0' || c > '9' || id > (INT_MAX - (c - '0')) / 10)
                throw core::VcsException("Invalid request id");
            id = id * 10 + c - '0';
        }
        if (id == 0) throw core::VcsException("Invalid request id");
        return id;
    }
public:
    explicit CommandService(storage::IRepositoryStorage& d)
        : disk(d), repository(repo, d), workspace(repo, d), commits(repo, d),
          history(repo), branches(repo, d, workspace),
          merges(repo, d, workspace, commits, history), remote(repo, d, workspace, history), files(d) {
        if (disk.initialized()) {disk.load(repo); history.rebuildIndex();}
    }
    std::string prompt() {files.refresh(); return files.prompt();}
    static std::string help() {
        return "help | exit\n"
            "touch <file> | write [-a] <file> \"<text>\" | cat <file>\n"
            "mkdir <dir> | cd <dir> | ls [dir] | tree [dir] | rm [-r] <path>\n"
            "git init\ngit register <name> <email>\n"
            "git add <path | .>\ngit rm <file>\ngit ls-files\ngit status\n"
            "git restore [--staged] <file>\ngit commit -m \"<message>\"\n"
            "git log\ngit show <commit_id>\ngit search \"<keyword>\"\n"
            "git search --prefix \"<prefix>\"\n"
            "git branch [name]\ngit checkout <branch | commit_id>\n"
            "git merge <branch | --abort>\ngit conflict resolve <file> --use <ours | theirs | manual>\n"
            "git revert <commit_id>\ngit remote <path>\ngit clone <remote> <local>\n"
            "git push <branch>\ngit pull <branch>\n"
            "git pull-request <source> <target> -m \"<title>\"\n"
            "git pull-request --list\ngit pull-request --accept <id>\ngit pull-request --reject <id>\n";
    }
    std::string execute(const std::string& line, bool& done) {
        auto a = parse(line);
        int n = a.size();
        if (n == 0) return "";
        if (n == 1 && a.get(0) == "exit") { done = true; return ""; }
        if (n == 1 && a.get(0) == "help") return help();
        if (a.get(0) != "git") return files.execute(a);
        if (n < 2) throw core::VcsException("Unknown command; use help");
        const auto& cmd = a.get(1);
        if (cmd == "init" && n == 2) {auto result=repository.init();history.rebuildIndex();return result;}
        if (cmd == "clone" && n == 4) {auto result=remote.clone(files.remoteInput(a.get(2)),files.remoteInput(a.get(3)));files.reset();history.rebuildIndex();return result;}
        repository.requireInitialized();
        if (repo.detached && (cmd == "add" || cmd == "rm" || cmd == "restore" ||
            cmd == "pull" || cmd == "push" || cmd == "remote" || cmd == "register" || cmd == "pull-request"))
            throw core::VcsException("Not allowed in Detached HEAD");
        if (cmd == "register" && n == 4) return repository.registerAuthor(a.get(2), a.get(3));
        if (cmd == "add" && n == 3) return workspace.add(files.resolve(a.get(2)));
        if (cmd == "rm" && n == 3) return workspace.rm(files.resolve(a.get(2)));
        if (cmd == "ls-files" && n == 2) return workspace.lsFiles();
        if (cmd == "status" && n == 2) return workspace.status();
        if (cmd == "restore" && n == 3) return workspace.restore(files.resolve(a.get(2)), false);
        if (cmd == "restore" && n == 4 && a.get(2) == "--staged") return workspace.restore(files.resolve(a.get(3)), true);
        if (cmd == "commit" && n == 4 && a.get(2) == "-m") {auto result=commits.commit(a.get(3));history.indexHead();return result;}
        if (cmd == "log" && n == 2) return history.log();
        if (cmd == "show" && n == 3) return history.show(a.get(2));
        if (cmd == "search" && n == 4 && a.get(2) == "--prefix") return history.searchPrefix(a.get(3));
        if (cmd == "search" && n == 3) return history.search(a.get(2));
        if (cmd == "branch" && n == 2) return branches.list();
        if (cmd == "branch" && n == 3) {auto result=branches.branch(a.get(2));history.indexBranch(a.get(2));return result;}
        if (cmd == "checkout" && n == 3) return branches.checkout(a.get(2));
        if (cmd == "merge" && n == 3) {auto result=a.get(2) == "--abort" ? merges.abort() : merges.merge(a.get(2));history.indexHead();return result;}
        if (cmd == "conflict" && n == 6 && a.get(2) == "resolve" && a.get(4) == "--use") {auto result=merges.resolve(files.resolve(a.get(3)), a.get(5));history.indexHead();return result;}
        if (cmd == "revert" && n == 3) {auto result=merges.revert(a.get(2));history.indexHead();return result;}
        if (cmd == "remote" && n == 3) return remote.remote(files.remoteInput(a.get(2)));
        if (cmd == "push" && n == 3) return remote.push(a.get(2));
        if (cmd == "pull" && n == 3) {auto result=remote.pull(a.get(2));history.rebuildIndex();return result;}
        if (cmd == "pull-request") {
            if (n == 3 && a.get(2) == "--list") return remote.listRequests();
            if (n == 4 && (a.get(2) == "--accept" || a.get(2) == "--reject"))
                return remote.resolveRequest(requestId(a.get(3)), a.get(2) == "--accept");
            if (n == 6 && a.get(4) == "-m") return remote.createRequest(a.get(2), a.get(3), a.get(5));
        }
        throw core::VcsException("Invalid command or syntax; use help");
    }
};
using CommandError = core::VcsException;
}
