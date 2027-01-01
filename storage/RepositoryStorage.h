#pragma once
#include "FileManager.h"

namespace storage {
    class RepositoryStorage final : public core::IStorage {
        FileManager disk;
        core::Commit loadCommit(const string& id) const;
        void loadBranches(core::Repository& repo) const;
    public:
        explicit RepositoryStorage(const string& path) : disk(path) {}
        string root() const override { return disk.root(); }
        string relative(const string& p) const override { return disk.relative(p); }
        string remotePath(const string& p) const override { return disk.external(p); }
        string clonePath(const string& p) const override {
            return disk.root() + "/" + relative(p);
        }
        bool exists() const override { return disk.exists(".mygit"); }
        bool empty() const override { return disk.empty(); }
        void initialize() override;
        void load(core::Repository& repo) const override;
        void saveConfig(const core::Config& config) override;
        void saveHead(const core::Repository& repo) override;
        void saveRef(const core::Branch& branch) override;
        void saveStage(const core::StagingArea& stage) override;
        void saveMerge(const core::MergeState& state) override;
        void saveCommit(const core::Commit& c, const IStorage& from) override;
        core::Requests requests() const override;
        void saveRequest(const core::PullRequest& pr) override;
        core::Paths paths(const string& prefix) const override { return disk.list(relative(prefix), true); }
        bool hasFile(const string& p) const override { return disk.regular(relative(p)); }
        string read(const string& p) const override { return disk.read(relative(p)); }
        void write(const string& p, const string& data) override { disk.write(relative(p), data); }
        void erase(const string& p) override { disk.erase(relative(p)); }
        string content(const core::TrackedFile& file) const override;
        string staged(const string& p) const override { return disk.read(".mygit/staging/files/" + relative(p)); }
        void stage(const string& p, const string& data) override {
            disk.write(".mygit/staging/files/" + relative(p), data);
        }
        void unstage(const string& p) override { disk.erase(".mygit/staging/files/" + relative(p)); }
    };

    class Factory final : public core::StorageFactory {
    public:
        core::IStorage* open(const string& path) const override { return new RepositoryStorage(path); }
    };
}
