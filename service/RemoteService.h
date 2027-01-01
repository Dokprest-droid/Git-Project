#pragma once
#include "WorkspaceService.h"
#include "HistoryService.h"
#include "BranchService.h"
namespace service {
class RemoteService {
    core::Repository& repo;storage::IRepositoryStorage& disk;WorkspaceService& workspace;HistoryService& history;
    std::string configured()const{if(repo.config.remotePath.empty())throw core::VcsException("Remote not configured");return repo.config.remotePath;}
    void transfer(core::Repository& from,core::Repository& to,const std::string& tip,const std::string& path,bool upload){
        storage::Paths ids;auto id=tip;while(!id.empty()&&!to.commits.find(id)){ids.add(id);id=from.getCommit(id).parentHash;}
        for(int i=ids.size()-1;i>=0;--i){auto c=ids.get(i);disk.copyCommit(path,c,upload);to.commits.insert(c,from.getCommit(c));}
    }
    // Missing ancestors are represented at the fork point so the branch tree can be rebuilt.
    void ensureBranch(core::Repository& from,core::Repository& to,const std::string& name,const std::string& tip){
        if(to.refs.contains(name))return;auto b=from.branches.find(name);if(!b||!b->parent)throw core::VcsException("Missing branch metadata");
        ensureBranch(from,to,b->parent->name,b->forkCommitId);to.branches.addBranch(name,b->parent->name,b->forkCommitId);to.refs.put(name,tip);
    }
public:
    RemoteService(core::Repository& r,storage::IRepositoryStorage& d,WorkspaceService& w,HistoryService& h):repo(r),disk(d),workspace(w),history(h){}
    std::string remote(const std::string& raw){auto path=disk.remotePath(raw);if(path==disk.root())throw core::VcsException("Remote cannot be current repository");repo.config.remotePath=path;disk.save(repo);return "Remote set to "+path+"\n";}
    std::string push(const std::string& branch){
        if(repo.merge.active())throw core::VcsException("Merge in progress");if(!repo.refs.contains(branch)||repo.refs.get(branch).empty())throw core::VcsException("Branch has no commits");auto path=configured();if(!disk.remoteExists(path))disk.initRemote(path);
        core::Repository r;disk.loadRemote(path,r);auto tip=repo.refs.get(branch);if(r.refs.contains(branch)&&!history.ancestor(r.refs.get(branch),tip))throw core::VcsException("Remote has newer or divergent commits");
        transfer(repo,r,tip,path,true);ensureBranch(repo,r,branch,tip);r.refs.put(branch,tip);disk.saveRemote(path,r);return "Pushed "+branch+"\n";
    }
    std::string pull(const std::string& branch){
        if(repo.merge.active())throw core::VcsException("Merge in progress");workspace.requireClean();auto path=configured();core::Repository r;disk.loadRemote(path,r);if(!r.refs.contains(branch)||r.refs.get(branch).empty())throw core::VcsException("Remote branch has no commits");auto tip=r.refs.get(branch);HistoryService rh(r);
        if(repo.refs.contains(branch)&&!rh.ancestor(repo.refs.get(branch),tip))throw core::VcsException("Local branch has unpushed commits");
        auto old=repo.current();transfer(r,repo,tip,path,false);ensureBranch(r,repo,branch,tip);repo.refs.put(branch,tip);if(!repo.detached&&repo.head==branch)workspace.restoreSnapshot(old,&repo.getCommit(tip));disk.save(repo);disk.load(repo);return "Pulled "+branch+"\n";
    }
    std::string clone(const std::string& source,const std::string& destination){
        auto path=disk.remotePath(source);auto dest=disk.remotePath(destination);disk.cloneRemote(path,dest);disk.load(repo);repo.config.remotePath=path;repo.head="main";repo.detached=false;repo.staging.clear();disk.clearStaged();repo.merge=core::MergeState{};workspace.restoreSnapshot(nullptr,repo.current());disk.save(repo);return "Cloned to "+dest+"\n";
    }
    std::string createRequest(const std::string& source,const std::string& target,const std::string& title){
        auto path=configured();core::Repository r;disk.loadRemote(path,r);if(source==target||!r.refs.contains(source)||!r.refs.contains(target)||r.refs.get(source).empty()||r.refs.get(target).empty())throw core::VcsException("Invalid remote branches");
        if(!HistoryService(r).ancestor(r.refs.get(target),r.refs.get(source)))throw core::VcsException("Fast-forward required");
        auto list=disk.readRequests(path);int id=1;for(int i=0;i<list.size();++i){const auto& p=list.get(i);if(p.status=="OPEN")throw core::VcsException("An open request already exists");if(p.id>=id)id=p.id+1;}
        list.add({id,source,target,title,"OPEN"});disk.writeRequests(path,list);return "Opened pull request #"+std::to_string(id)+"\n";
    }
    std::string listRequests(){auto path=configured();if(!disk.remoteExists(path))throw core::VcsException("Remote repository not found");auto list=disk.readRequests(path);std::string out;for(int i=0;i<list.size();++i){const auto& p=list.get(i);out+=std::to_string(p.id)+" "+p.source+" -> "+p.target+" "+p.status+" "+p.title+"\n";}return out.empty()?"No pull requests\n":out;}
    std::string resolveRequest(int id,bool accept){auto path=configured();core::Repository r;disk.loadRemote(path,r);auto list=disk.readRequests(path);for(int i=0;i<list.size();++i){auto& p=list.get(i);if(p.id!=id)continue;if(p.status!="OPEN")throw core::VcsException("Request is not open");if(accept){if(!HistoryService(r).ancestor(r.refs.get(p.target),r.refs.get(p.source)))throw core::VcsException("Fast-forward required");r.refs.put(p.target,r.refs.get(p.source));disk.saveRemote(path,r);}p.status=accept?"MERGED":"REJECTED";disk.writeRequests(path,list);return p.status+"\n";}throw core::VcsException("Request not found");}
};
}
