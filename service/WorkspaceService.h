#pragma once
#include "../storage/IRepositoryStorage.h"
#include "../algorithms/Hasher.h"
#include <sstream>
namespace service {
class WorkspaceService {
    core::Repository& repo;
    storage::IRepositoryStorage& disk;
    static bool inPath(const std::string& file,const std::string& path){return path=="."||file==path||file.rfind(path+"/",0)==0;}
public:
    WorkspaceService(core::Repository& r,storage::IRepositoryStorage& d):repo(r),disk(d){}
    const core::TrackedFile* committed(const std::string& path) const {auto c=repo.current();return c?c->files.find(path):nullptr;}
    static std::string contentHash(const std::string& content){return algorithms::Hasher::hash("blob",content);}
    void unstage(const std::string& path){repo.staging.remove(path);disk.eraseStaged(path);}
    void stageFile(const std::string& path){
        auto old=committed(path);
        if(!disk.workingExists(path)){unstage(path);if(old)repo.staging.put(path,{path,"",core::ChangeType::DELETED});return;}
        auto text=disk.readWorking(path);auto hash=contentHash(text);
        if(old&&old->hash==hash){unstage(path);return;}
        disk.writeStaged(path,text);repo.staging.put(path,{path,hash,old?core::ChangeType::MODIFIED:core::ChangeType::ADDED});
    }
    std::string add(const std::string& input){
        auto path=disk.normalize(input);auto files=disk.workingFiles(path);storage::Paths missing;
        if(auto c=repo.current())c->files.forEach([&](const std::string& p,const core::TrackedFile&){if(inPath(p,path)&&!disk.workingExists(p))missing.add(p);});
        repo.staging.forEach([&](const std::string& p,const core::StageEntry&){if(inPath(p,path)&&!disk.workingExists(p))missing.add(p);});
        if(path!="."&&files.isEmpty()&&missing.isEmpty())throw core::VcsException("Path not found: "+path);
        for(int i=0;i<missing.size();++i)stageFile(missing.get(i));
        for(int i=0;i<files.size();++i)stageFile(files.get(i));
        disk.save(repo);return "";
    }
    std::string rm(const std::string& input){auto p=disk.normalize(input);if(!committed(p)&&!repo.staging.find(p))throw core::VcsException("File not tracked");if(disk.workingExists(p))disk.eraseWorking(p);stageFile(p);disk.save(repo);return "";}
    std::string restore(const std::string& input,bool staged){
        auto p=disk.normalize(input);auto entry=repo.staging.find(p);auto old=committed(p);
        if(staged){if(!entry)throw core::VcsException("File not staged");unstage(p);disk.save(repo);return "";}
        if(entry){if(entry->type==core::ChangeType::DELETED){if(disk.workingExists(p))disk.eraseWorking(p);}else disk.writeWorking(p,disk.readStaged(p));}
        else if(old)disk.writeWorking(p,disk.readSnapshot(*old));else throw core::VcsException("File not tracked");return "";
    }
    std::string lsFiles()const{
        datastructures::AVLTree<std::string,bool> files;
        if(auto c=repo.current())c->files.forEach([&](const std::string& p,const core::TrackedFile&){files.put(p,true);});
        repo.staging.forEach([&](const std::string& p,const core::StageEntry& e){if(e.type==core::ChangeType::DELETED)files.remove(p);else files.put(p,true);});
        std::string text;files.forEach([&](const std::string& p,bool){text+=p+"\n";});return text;
    }
    struct Status {storage::Paths staged,modified,deleted,untracked;bool clean()const{return staged.isEmpty()&&modified.isEmpty()&&deleted.isEmpty()&&untracked.isEmpty();}};
    Status inspect()const{
        Status result;datastructures::AVLTree<std::string,std::string> reference;
        if(auto c=repo.current())c->files.forEach([&](const std::string& p,const core::TrackedFile& f){reference.put(p,f.hash);});
        repo.staging.forEach([&](const std::string& p,const core::StageEntry& e){result.staged.add(core::changeName(e.type)+": "+p);if(e.type==core::ChangeType::DELETED)reference.remove(p);else reference.put(p,e.hash);});
        reference.forEach([&](const std::string& p,const std::string& hash){if(!disk.workingExists(p))result.deleted.add(p);else if(contentHash(disk.readWorking(p))!=hash)result.modified.add(p);});
        auto files=disk.workingFiles(".");for(int i=0;i<files.size();++i){auto p=files.get(i);if(!reference.find(p)){if(!committed(p)&&!repo.staging.find(p))result.untracked.add(p);else result.modified.add(p);}}
        return result;
    }
    std::string status()const{
        auto s=inspect();std::string out=repo.detached?"Detached HEAD at "+repo.head+"\n":"On branch "+repo.head+"\n";
        if(repo.merge.active())out+="Merge in progress: "+repo.merge.sourceBranch+"\n";
        auto print=[&](const std::string& label,const storage::Paths& paths){if(paths.isEmpty())return;out+=label+":\n";for(int i=0;i<paths.size();++i)out+="  "+paths.get(i)+"\n";};
        print("Staged",s.staged);print("Modified",s.modified);print("Deleted",s.deleted);print("Untracked",s.untracked);if(s.clean())out+="Working area clean\n";return out;
    }
    void requireClean()const{if(!inspect().clean())throw core::VcsException("Working area and staging must be clean");}
    void restoreSnapshot(const core::Commit* from,const core::Commit* to){
        if(from)from->files.forEach([&](const std::string& p,const core::TrackedFile&){if(disk.workingExists(p))disk.eraseWorking(p);});
        if(to)to->files.forEach([&](const std::string& p,const core::TrackedFile& f){disk.writeWorking(p,disk.readSnapshot(f));});
    }
};
}
