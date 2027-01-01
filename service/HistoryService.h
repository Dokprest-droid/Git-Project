#pragma once
#include "../core/Repository.h"
#include "../datastructures/MyPriorityQueue.h"
#include "../datastructures/MyTrie.h"
#include "../datastructures/MyHashMap.h"
namespace service {
class HistoryService {
    core::Repository& repo;
    datastructures::MyTrie commitWords, branchNames;
    datastructures::MyHashMap<std::string,bool> indexedCommits, indexedBranches;
    static bool wordByte(unsigned char c){return (c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c>=128;}
    void indexCommit(const core::Commit& c){
        if(indexedCommits.contains(c.hash))return;
        datastructures::MyHashMap<std::string,bool> words;std::string word;
        auto flush=[&]{if(word.empty())return;word=datastructures::MyTrie::lower(word);if(!words.contains(word)){words.put(word,true);commitWords.insert(word,c.hash);}word.clear();};
        for(unsigned char ch:c.message){if(wordByte(ch))word+=static_cast<char>(ch);else flush();}flush();indexedCommits.put(c.hash,true);
    }
    static std::string describe(const core::Commit& c){return "commit "+c.hash+"\nAuthor: "+c.authorName+" <"+c.authorEmail+">\nTimestamp: "+std::to_string(c.timestamp)+"\n    "+c.message+"\n";}
public:
    explicit HistoryService(core::Repository& r):repo(r){}
    void indexBranch(const std::string& name){if(!indexedBranches.contains(name)){branchNames.insert(name,name);indexedBranches.put(name,true);}}
    void indexHead(){if(auto c=repo.current())indexCommit(*c);}
    void rebuildIndex(){commitWords.clear();branchNames.clear();indexedCommits.clear();indexedBranches.clear();repo.commits.forEach([&](const std::string&,const core::Commit& c){indexCommit(c);});auto names=repo.branches.listBranches();for(int i=0;i<names.size();++i)indexBranch(names.get(i));}
    std::string searchPrefix(const std::string& key)const{
        if(key.empty())throw core::VcsException("Empty prefix");
        std::string out="Branches:\n";bool any=false;
        branchNames.prefix(key,[&](const std::string& n){out+="  "+n+"\n";any=true;});if(!any)out+="  No matches\n";
        out+="Commits:\n";
        struct Result{const core::Commit* c=nullptr;bool operator<(const Result& b)const{return c->timestamp!=b.c->timestamp?c->timestamp<b.c->timestamp:c->hash<b.c->hash;}};
        datastructures::MyPriorityQueue<Result> queue;datastructures::MyHashMap<std::string,bool> seen;
        commitWords.prefix(key,[&](const std::string& id){if(!seen.contains(id)){seen.put(id,true);queue.push({&repo.getCommit(id)});}});
        if(queue.isEmpty())out+="  No matches\n";while(!queue.isEmpty())out+=describe(*queue.pop().c);return out;
    }
    bool ancestor(const std::string& old,const std::string& tip)const{auto id=tip;while(!id.empty()){if(id==old)return true;id=repo.getCommit(id).parentHash;}return old.empty();}
    std::string log()const{
        auto id=repo.headId();if(id.empty())return "No commits yet\n";std::string out;
        if(repo.detached){while(!id.empty()){const auto& c=repo.getCommit(id);out+=describe(c);id=c.parentHash;}return out;}
        auto b=repo.branches.find(repo.head);
        while(b&&!id.empty()){
            auto p=b->commits.getTail();while(p&&p->data!=id)p=p->prev;
            if(p){for(;p&&!id.empty();p=p->prev){if(p->data!=id)continue;const auto& c=repo.getCommit(p->data);out+=describe(c);id=c.parentHash;}}
            b=b->parent;
        }
        // A separately pushed child may have ancestors whose branch ref has not been pushed.
        while(!id.empty()){const auto& c=repo.getCommit(id);out+=describe(c);id=c.parentHash;}
        return out;
    }
    std::string show(const std::string& id)const{
        const auto& c=repo.getCommit(id);std::string out=describe(c)+"Parent: "+c.parentHash+"\nChanged files:\n";
        auto parent=repo.commits.find(c.parentHash);
        c.files.forEach([&](const std::string& p,const core::TrackedFile& f){if(f.sourceCommitId==c.hash)out+=(parent&&parent->files.find(p)?"modified: ":"new: ")+p+"\n";});
        if(parent)parent->files.forEach([&](const std::string& p,const core::TrackedFile&){if(!c.files.find(p))out+="deleted: "+p+"\n";});return out;
    }
    std::string search(const std::string& key)const{
        if(key.empty())throw core::VcsException("Empty keyword");
        struct Result {const core::Commit* commit=nullptr;int score=0;bool operator<(const Result& b)const{return score!=b.score?score<b.score:commit->timestamp<b.commit->timestamp;}};
        datastructures::MyPriorityQueue<Result> queue;
        repo.commits.forEach([&](const std::string&,const core::Commit& c){int score=0;size_t p=0;while((p=c.message.find(key,p))!=std::string::npos){++score;p+=key.size();}if(score)queue.push({&c,score});});
        std::string out;while(!queue.isEmpty()){auto r=queue.pop();out+="Score: "+std::to_string(r.score)+"\n"+describe(*r.commit);}return out.empty()?"No matches\n":out;
    }
};
}
