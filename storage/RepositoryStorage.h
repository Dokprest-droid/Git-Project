#pragma once
#include "IRepositoryStorage.h"
#include "FileManager.h"
#include <iomanip>
namespace storage {
class RepositoryStorage : public IRepositoryStorage {
    std::string location;
    std::string meta(const std::string& path) const { return location+"/.mygit/"+path; }
    static void require(bool ok) { if(!ok)throw core::VcsException("Invalid repository metadata"); }
    core::Commit readCommit(const std::string& id) const {
        core::Commit c; c.hash=id;
        std::istringstream in(FileManager::read(meta("commits/"+id+"/metadata")));
        require(bool(in>>std::quoted(c.parentHash)>>std::quoted(c.authorName)>>std::quoted(c.authorEmail)>>c.timestamp>>std::quoted(c.message)));
        std::istringstream files(FileManager::read(meta("commits/"+id+"/manifest")));
        core::TrackedFile f;
        while(files>>std::ws&&!files.eof()){require(bool(files>>std::quoted(f.path)>>std::quoted(f.hash)>>std::quoted(f.sourceCommitId)));c.files.put(f.path,f);}
        return c;
    }
public:
    explicit RepositoryStorage(const std::string& path):location(FileManager::absolute(path)) {}
    const std::string& root() const override {return location;}
    void setRoot(const std::string& path) override {location=FileManager::absolute(path);}
    bool initialized() const override {return FileManager::exists(meta("HEAD"));}
    void init(core::Repository& r) override {
        if(FileManager::exists(meta("")))throw core::VcsException("Repository already exists");
        FileManager::mkdir(meta("commits"));FileManager::mkdir(meta("refs/heads"));FileManager::mkdir(meta("staging/files"));
        r.branches.initialize();r.refs.put("main","");save(r);
    }
    void load(core::Repository& r) override {
        r.commits.clear();r.branches.clear();r.refs.clear();r.staging.clear();r.merge=core::MergeState{};
        auto ids=FileManager::entries(meta("commits"),true);
        for(int i=0;i<ids.size();++i)r.commits.insert(ids.get(i),readCommit(ids.get(i)));
        std::string head=FileManager::read(meta("HEAD"));r.detached=head.rfind("ref: ",0)!=0;r.head=r.detached?head:head.substr(5);
        std::istringstream conf(FileManager::read(meta("config")));require(bool(conf>>std::quoted(r.config.name)>>std::quoted(r.config.email)>>std::quoted(r.config.remotePath)));
        auto names=FileManager::entries(meta("refs/heads"),false);datastructures::MyArrayList<core::Branch> pending;
        for(int i=0;i<names.size();++i){core::Branch b;b.name=names.get(i);std::istringstream ref(FileManager::read(meta("refs/heads/"+b.name)));require(bool(ref>>std::quoted(b.tip)>>std::quoted(b.parentName)>>std::quoted(b.forkCommitId)));r.refs.put(b.name,b.tip);if(b.name!="main")pending.add(b);}
        require(r.refs.contains("main"));r.branches.initialize();
        while(!pending.isEmpty()){int before=pending.size();for(int i=0;i<pending.size();){auto b=pending.get(i);if(r.branches.find(b.parentName)){r.branches.addBranch(b.name,b.parentName,b.forkCommitId);pending.removeAt(i);}else ++i;}require(pending.size()<before);}
        // Rebuild each branch from its tip up to its fork, then reverse the ids.
        for(int i=0;i<names.size();++i){auto b=r.branches.find(names.get(i));Paths chain;std::string id=r.refs.get(b->name);while(!id.empty()&&id!=b->forkCommitId){require(chain.size()<r.commits.size());chain.add(id);id=r.getCommit(id).parentHash;}require(id==b->forkCommitId);for(int j=chain.size()-1;j>=0;--j)b->commits.add(chain.get(j));}
        std::istringstream stage(FileManager::read(meta("staging/index")));core::StageEntry e;int type;
        while(stage>>std::ws&&!stage.eof()){require(bool(stage>>std::quoted(e.path)>>std::quoted(e.hash)>>type));require(type>=0&&type<=2);e.type=static_cast<core::ChangeType>(type);r.staging.put(e.path,e);}
        if(FileManager::exists(meta("MERGE_STATE"))){std::istringstream in(FileManager::read(meta("MERGE_STATE")));require(bool(in>>std::quoted(r.merge.sourceBranch)>>std::quoted(r.merge.baseId)>>std::quoted(r.merge.sourceId)));core::Conflict c;while(in>>std::ws&&!in.eof()){require(bool(in>>std::quoted(c.path)));r.merge.conflicts.add(c);}}
    }
    void save(const core::Repository& r) override {
        FileManager::write(meta("HEAD"),(r.detached?"":"ref: ")+r.head);
        std::ostringstream conf;conf<<std::quoted(r.config.name)<<' '<<std::quoted(r.config.email)<<' '<<std::quoted(r.config.remotePath);FileManager::write(meta("config"),conf.str());
        auto names=r.branches.listBranches();for(int i=0;i<names.size();++i){auto b=r.branches.find(names.get(i));std::ostringstream out;out<<std::quoted(r.refs.get(b->name))<<' '<<std::quoted(b->parent?b->parent->name:"")<<' '<<std::quoted(b->forkCommitId);FileManager::write(meta("refs/heads/"+b->name),out.str());}
        std::ostringstream stage;r.staging.forEach([&](const std::string&,const core::StageEntry& e){stage<<std::quoted(e.path)<<' '<<std::quoted(e.hash)<<' '<<static_cast<int>(e.type)<<'\n';});FileManager::write(meta("staging/index"),stage.str());
        if(r.merge.active()){std::ostringstream out;out<<std::quoted(r.merge.sourceBranch)<<' '<<std::quoted(r.merge.baseId)<<' '<<std::quoted(r.merge.sourceId)<<'\n';for(int i=0;i<r.merge.conflicts.size();++i)out<<std::quoted(r.merge.conflicts.get(i).path)<<'\n';FileManager::write(meta("MERGE_STATE"),out.str());}else if(FileManager::exists(meta("MERGE_STATE")))FileManager::erase(meta("MERGE_STATE"));
    }
    void saveCommit(const core::Commit& c) override {
        std::string dir=meta("commits/"+c.hash+"/");FileManager::mkdir(dir+"files");
        std::ostringstream out;out<<std::quoted(c.parentHash)<<' '<<std::quoted(c.authorName)<<' '<<std::quoted(c.authorEmail)<<' '<<c.timestamp<<' '<<std::quoted(c.message);FileManager::write(dir+"metadata",out.str());
        std::ostringstream manifest;c.files.forEach([&](const std::string&,const core::TrackedFile& f){manifest<<std::quoted(f.path)<<' '<<std::quoted(f.hash)<<' '<<std::quoted(f.sourceCommitId)<<'\n';});FileManager::write(dir+"manifest",manifest.str());
    }
    std::string normalize(const std::string& p)const override{return FileManager::normalize(location,p);}
    Paths workingFiles(const std::string& p)const override{return FileManager::workingFiles(location,normalize(p));}
    bool workingExists(const std::string& p)const override{auto f=location+"/"+normalize(p);return FileManager::exists(f)&&!FileManager::directory(f);}
    std::string readWorking(const std::string& p)const override{return FileManager::read(location+"/"+normalize(p));}
    void writeWorking(const std::string& p,const std::string& s)override{FileManager::write(location+"/"+normalize(p),s);}
    void eraseWorking(const std::string& p)override{FileManager::removeWorking(location,p);}
    std::string readStaged(const std::string& p)const override{return FileManager::read(meta("staging/files/"+normalize(p)));}
    void writeStaged(const std::string& p,const std::string& s)override{FileManager::write(meta("staging/files/"+normalize(p)),s);}
    void eraseStaged(const std::string& p)override{auto f=meta("staging/files/"+normalize(p));if(FileManager::exists(f)&&!FileManager::directory(f))FileManager::erase(f);}
    void clearStaged()override{FileManager::eraseTree(meta("staging/files"));FileManager::mkdir(meta("staging/files"));}
    std::string readSnapshot(const core::TrackedFile& f)const override{return FileManager::read(meta("commits/"+f.sourceCommitId+"/files/"+normalize(f.path)));}
    std::string remotePath(const std::string& path)const override {
        auto p=fs::u8path(path);return FileManager::absolute((p.is_absolute()?p:fs::u8path(location)/p).generic_u8string());
    }
    bool remoteExists(const std::string& path)const override{return FileManager::exists(path+"/.mygit/HEAD");}
    void initRemote(const std::string& path)override{
        if(path==location)throw core::VcsException("Remote cannot be current repository");
        if(FileManager::exists(path)&&(!FileManager::directory(path)||!FileManager::empty(path)))throw core::VcsException("Remote directory must be empty");
        RepositoryStorage remote(path);core::Repository r;remote.init(r);
    }
    void loadRemote(const std::string& path,core::Repository& r)override{if(!remoteExists(path))throw core::VcsException("Remote repository not found");RepositoryStorage(path).load(r);}
    void saveRemote(const std::string& path,const core::Repository& r)override{RepositoryStorage(path).save(r);}
    void copyCommit(const std::string& path,const std::string& id,bool upload)override{
        std::string remote=path+"/.mygit/commits/"+id,local=meta("commits/"+id);FileManager::copyTree(upload?local:remote,upload?remote:local);
    }
    void cloneRemote(const std::string& source,const std::string& dest)override{
        if(!remoteExists(source))throw core::VcsException("Remote repository not found");
        if(source==dest||FileManager::exists(dest)&&(!FileManager::directory(dest)||!FileManager::empty(dest)))throw core::VcsException("Clone destination must be empty");
        FileManager::copyTree(source+"/.mygit",dest+"/.mygit");setRoot(dest);
    }
    datastructures::MyArrayList<core::PullRequest> readRequests(const std::string& path)const override{
        datastructures::MyArrayList<core::PullRequest> list;auto file=path+"/.mygit/pull-requests/requests";if(!FileManager::exists(file))return list;
        std::istringstream in(FileManager::read(file));core::PullRequest p;while(in>>std::ws&&!in.eof()){require(bool(in>>p.id>>std::quoted(p.source)>>std::quoted(p.target)>>std::quoted(p.title)>>std::quoted(p.status)));list.add(p);}return list;
    }
    void writeRequests(const std::string& path,const datastructures::MyArrayList<core::PullRequest>& list)override{
        std::ostringstream out;for(int i=0;i<list.size();++i){const auto& p=list.get(i);out<<p.id<<' '<<std::quoted(p.source)<<' '<<std::quoted(p.target)<<' '<<std::quoted(p.title)<<' '<<std::quoted(p.status)<<'\n';}FileManager::write(path+"/.mygit/pull-requests/requests",out.str());
    }
    void writeSnapshot(const std::string& id,const std::string& p,const std::string& s)override{FileManager::write(meta("commits/"+id+"/files/"+normalize(p)),s);}
};
}
