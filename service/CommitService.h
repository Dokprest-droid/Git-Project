#pragma once
#include "WorkspaceService.h"
#include <chrono>
#include <iomanip>
namespace service {
class CommitService {
    core::Repository& repo;
    storage::IRepositoryStorage& disk;
public:
    CommitService(core::Repository& r,storage::IRepositoryStorage& d):repo(r),disk(d){}
    void requireAuthor() const {if(repo.config.name.empty()||repo.config.email.empty())throw core::VcsException("Run git register first");}
    void requireAttached()const{if(repo.detached)throw core::VcsException("Not allowed in Detached HEAD");}
    std::string commit(const std::string& message,bool internal=false){
        requireAttached();requireAuthor();if(message.empty())throw core::VcsException("Empty commit message");
        if(repo.merge.active()&&!internal)throw core::VcsException("Merge in progress");
        if(repo.staging.size()==0&&!internal)throw core::VcsException("Nothing staged");
        core::Commit c;c.parentHash=repo.headId();c.authorName=repo.config.name;c.authorEmail=repo.config.email;c.message=message;
        c.timestamp=std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count();
        if(auto old=repo.current())c.files=old->files;
        repo.staging.forEach([&](const std::string& p,const core::StageEntry& e){if(e.type==core::ChangeType::DELETED)c.files.remove(p);else c.files.put(p,{p,e.hash,""});});
        // The hash uses a canonical list sorted by file path, not physical storage addresses.
        std::ostringstream meta;meta<<std::quoted(c.parentHash)<<' '<<std::quoted(c.authorName)<<' '<<std::quoted(c.authorEmail)<<' '<<c.timestamp<<' '<<std::quoted(c.message)<<'\n';
        c.files.forEach([&](const std::string& p,const core::TrackedFile& f){meta<<std::quoted(p)<<' '<<f.hash<<'\n';});
        c.hash=algorithms::Hasher::hash("commit",meta.str());if(repo.commits.find(c.hash))throw core::VcsException("Duplicate commit id");
        repo.staging.forEach([&](const std::string& p,const core::StageEntry& e){if(e.type!=core::ChangeType::DELETED){auto f=c.files.find(p);f->sourceCommitId=c.hash;disk.writeSnapshot(c.hash,p,disk.readStaged(p));}});
        disk.saveCommit(c);repo.commits.insert(c.hash,c);repo.refs.put(repo.head,c.hash);repo.branches.addCommit(repo.head,c.hash);
        repo.staging.clear();disk.clearStaged();disk.save(repo);return "["+repo.head+" "+c.hash+"] "+message+"\n";
    }
};
}
