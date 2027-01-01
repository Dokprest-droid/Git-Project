#pragma once
#include "Repository.h"

namespace core {
    class IStorage {
    public:
        virtual ~IStorage() = default;
        virtual string root() const = 0;
        virtual string relative(const string& path) const = 0;
        virtual string remotePath(const string& path) const = 0;
        virtual string clonePath(const string& path) const = 0;
        virtual bool exists() const = 0;
        virtual bool empty() const = 0;
        virtual void initialize() = 0;
        virtual void load(Repository& repo) const = 0;
        virtual void saveConfig(const Config& config) = 0;
        virtual void saveHead(const Repository& repo) = 0;
        virtual void saveRef(const Branch& branch) = 0;
        virtual void saveStage(const StagingArea& stage) = 0;
        virtual void saveMerge(const MergeState& state) = 0;
        virtual void saveCommit(const Commit& c, const IStorage& from) = 0;
        virtual Requests requests() const = 0;
        virtual void saveRequest(const PullRequest& pr) = 0;
        virtual Paths paths(const string& prefix = ".") const = 0;
        virtual bool hasFile(const string& path) const = 0;
        virtual string read(const string& path) const = 0;
        virtual void write(const string& path, const string& data) = 0;
        virtual void erase(const string& path) = 0;
        virtual string content(const TrackedFile& file) const = 0;
        virtual string staged(const string& path) const = 0;
        virtual void stage(const string& path, const string& data) = 0;
        virtual void unstage(const string& path) = 0;
    };

    class StorageFactory {
    public:
        virtual ~StorageFactory() = default;
        virtual IStorage* open(const string& path) const = 0;
    };
}
