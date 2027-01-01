#pragma once
#include "../core/Repository.h"
#include "../core/PullRequest.h"
namespace storage {
using Paths = datastructures::MyArrayList<std::string>;
class IRepositoryStorage {
public:
    virtual ~IRepositoryStorage() = default;
    virtual const std::string& root() const = 0;
    virtual void setRoot(const std::string&) = 0;
    virtual bool initialized() const = 0;
    virtual void init(core::Repository&) = 0;
    virtual void load(core::Repository&) = 0;
    virtual void save(const core::Repository&) = 0;
    virtual void saveCommit(const core::Commit&) = 0;
    virtual std::string normalize(const std::string&) const = 0;
    virtual Paths workingFiles(const std::string&) const = 0;
    virtual bool workingExists(const std::string&) const = 0;
    virtual std::string readWorking(const std::string&) const = 0;
    virtual void writeWorking(const std::string&,const std::string&) = 0;
    virtual void eraseWorking(const std::string&) = 0;
    virtual std::string readStaged(const std::string&) const = 0;
    virtual void writeStaged(const std::string&,const std::string&) = 0;
    virtual void eraseStaged(const std::string&) = 0;
    virtual void clearStaged() = 0;
    virtual std::string readSnapshot(const core::TrackedFile&) const = 0;
    virtual std::string remotePath(const std::string&) const = 0;
    virtual bool remoteExists(const std::string&) const = 0;
    virtual void initRemote(const std::string&) = 0;
    virtual void loadRemote(const std::string&,core::Repository&) = 0;
    virtual void saveRemote(const std::string&,const core::Repository&) = 0;
    virtual void copyCommit(const std::string&,const std::string&,bool) = 0;
    virtual void cloneRemote(const std::string&,const std::string&) = 0;
    virtual datastructures::MyArrayList<core::PullRequest> readRequests(const std::string&) const = 0;
    virtual void writeRequests(const std::string&,const datastructures::MyArrayList<core::PullRequest>&) = 0;
    virtual void writeSnapshot(const std::string&,const std::string&,const std::string&) = 0;
};
}
