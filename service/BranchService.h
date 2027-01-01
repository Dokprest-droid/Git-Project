#pragma once
#include "WorkspaceService.h"
namespace service {
class BranchService {
    core::Repository& repo;storage::IRepositoryStorage& disk;WorkspaceService& workspace;
public:
    BranchService(core::Repository& r,storage::IRepositoryStorage& d,WorkspaceService& w):repo(r),disk(d),workspace(w){}
    static void validateName(const std::string& name){if(name.empty())throw core::VcsException("Invalid branch name");for(char c:name)if(!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='-'||c=='_'))throw core::VcsException("Invalid branch name");}
    std::string list()const{
        std::string out;
        auto render=[&](auto&& self,const datastructures::BranchTree::Node* node,const std::string& prefix,const std::string& connector)->void{
            if(!node)return;out+=prefix+connector+(!repo.detached&&node->name==repo.head?"* ":"  ")+node->name;
            if(node->parent)out+=" [fork: "+node->forkCommitId+"]";out+="\n";
            auto next=prefix+(connector=="|-- "?"|   ":connector=="`-- "?"    ":"");
            for(int i=0;i<node->children.size();++i)self(self,node->children.get(i),next,i==node->children.size()-1?"`-- ":"|-- ");
        };
        render(render,repo.branches.find("main"),"","");return out;
    }
    std::string branch(const std::string& name){validateName(name);if(repo.detached||repo.headId().empty())throw core::VcsException("Cannot create branch before first commit or in Detached HEAD");if(repo.merge.active())throw core::VcsException("Merge in progress");auto tip=repo.headId();repo.branches.addBranch(name,repo.head,tip);repo.refs.put(name,tip);disk.save(repo);return "Created branch "+name+"\n";}
    std::string checkout(const std::string& target){
        if(repo.commits.size()==0)throw core::VcsException("No commits yet");if(repo.merge.active())throw core::VcsException("Merge in progress");workspace.requireClean();
        bool branch=repo.refs.contains(target);auto id=branch?repo.refs.get(target):target;const auto& c=repo.getCommit(id);
        workspace.restoreSnapshot(repo.current(),&c);repo.detached=!branch;repo.head=target;disk.save(repo);return branch?"Switched to branch '"+target+"'\n":"Detached HEAD at "+target+"\n";
    }
};
}
