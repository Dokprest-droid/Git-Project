#pragma once
#include "CommitService.h"
#include "HistoryService.h"
#include "../algorithms/DiffEngine.h"
namespace service {
class MergeService {
    core::Repository& repo;storage::IRepositoryStorage& disk;WorkspaceService& workspace;CommitService& commits;HistoryService& history;
    std::string lca(std::string ours,std::string theirs)const{
        datastructures::MyHashMap<std::string,bool> visited;
        while(!ours.empty()){visited.put(ours,true);ours=repo.getCommit(ours).parentHash;}
        while(!theirs.empty()){if(visited.contains(theirs))return theirs;theirs=repo.getCommit(theirs).parentHash;}
        return "";
    }
    std::string content(const core::TrackedFile* f)const{return f?disk.readSnapshot(*f):"";}
    void apply(const std::string& path,const core::TrackedFile* f){if(f)disk.writeWorking(path,content(f));else if(disk.workingExists(path))disk.eraseWorking(path);workspace.stageFile(path);}
    std::string finish(){auto message="Merge branch '"+repo.merge.sourceBranch+"' into '"+repo.head+"'";auto result=commits.commit(message,true);repo.merge=core::MergeState{};disk.save(repo);return result;}
    void requireReady()const{commits.requireAttached();commits.requireAuthor();if(repo.headId().empty())throw core::VcsException("No commits yet");if(repo.merge.active())throw core::VcsException("Merge in progress");workspace.requireClean();}
public:
    MergeService(core::Repository& r,storage::IRepositoryStorage& d,WorkspaceService& w,CommitService& c,HistoryService& h):repo(r),disk(d),workspace(w),commits(c),history(h){}
    std::string merge(const std::string& source){
        requireReady();if(source==repo.head||!repo.refs.contains(source))throw core::VcsException("Invalid source branch");
        auto sourceId=repo.refs.get(source);if(sourceId.empty())throw core::VcsException("Source has no commits");auto baseId=lca(repo.headId(),sourceId);if(baseId==sourceId)return "Already up to date\n";
        const auto& theirs=repo.getCommit(sourceId);auto ours=repo.current();auto base=repo.commits.find(baseId);
        auto changes=algorithms::DiffEngine::changes(base,&theirs);repo.merge.sourceBranch=source;repo.merge.sourceId=sourceId;repo.merge.baseId=baseId;
        std::string out;
        for(int i=0;i<changes.size();++i){const auto& change=changes.get(i);auto t=theirs.files.find(change.path);auto o=ours->files.find(change.path);std::string oursHash=o?o->hash:"";
            if(oursHash==change.sourceHash)continue;
            if(oursHash==change.baseHash)apply(change.path,t);
            else{disk.writeWorking(change.path,algorithms::DiffEngine::conflictText(content(o),content(t)));repo.merge.conflicts.add({change.path});out+="CONFLICT: "+change.path+"\n";}}
        if(repo.merge.conflicts.isEmpty())return finish();disk.save(repo);return out+"Merge stopped; resolve conflicts with git conflict resolve\n";
    }
    std::string resolve(const std::string& raw,const std::string& option){
        if(!repo.merge.active())throw core::VcsException("No merge in progress");auto p=disk.normalize(raw);int index=-1;for(int i=0;i<repo.merge.conflicts.size();++i)if(repo.merge.conflicts.get(i).path==p)index=i;if(index<0)throw core::VcsException("File is not conflicted");
        if(option=="ours")apply(p,repo.current()->files.find(p));else if(option=="theirs")apply(p,repo.getCommit(repo.merge.sourceId).files.find(p));else if(option=="manual"){if(disk.workingExists(p)&&algorithms::DiffEngine::hasMarkers(disk.readWorking(p)))throw core::VcsException("Conflict markers remain");workspace.stageFile(p);}else throw core::VcsException("Use ours, theirs or manual");
        repo.merge.conflicts.removeAt(index);std::string out="Resolved "+p+"\n";if(repo.merge.conflicts.isEmpty())return out+finish();disk.save(repo);return out;
    }
    std::string abort(){
        if(!repo.merge.active())throw core::VcsException("No merge in progress");storage::Paths changed;
        repo.staging.forEach([&](const std::string& p,const core::StageEntry&){changed.add(p);});
        for(int i=0;i<repo.merge.conflicts.size();++i)changed.add(repo.merge.conflicts.get(i).path);
        for(int i=0;i<changed.size();++i)if(disk.workingExists(changed.get(i)))disk.eraseWorking(changed.get(i));
        workspace.restoreSnapshot(nullptr,repo.current());repo.staging.clear();disk.clearStaged();repo.merge=core::MergeState{};disk.save(repo);return "Merge aborted\n";
    }
    std::string revert(const std::string& id){
        requireReady();const auto& target=repo.getCommit(id);if(!history.ancestor(id,repo.headId()))throw core::VcsException("Commit is not in current branch history");auto parent=repo.commits.find(target.parentHash);auto changes=algorithms::DiffEngine::changes(parent,&target);
        for(int i=0;i<changes.size();++i){const auto& change=changes.get(i);auto current=repo.headId();while(current!=id){const auto& c=repo.getCommit(current);auto f=c.files.find(change.path);if((f?f->hash:"")!=change.sourceHash)throw core::VcsException("File changed after commit: "+change.path);current=c.parentHash;}}
        for(int i=0;i<changes.size();++i){auto p=changes.get(i).path;apply(p,parent?parent->files.find(p):nullptr);}
        return commits.commit("Revert \""+target.message+"\"",true);
    }
};
}
