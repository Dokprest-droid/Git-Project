#pragma once
#include "../core/Commit.h"
#include "../datastructures/MyArrayList.h"
namespace algorithms {
struct FileChange {
    std::string path, baseHash, sourceHash;
};
class DiffEngine {
public:
    static datastructures::MyArrayList<FileChange> changes(const core::Commit* base,const core::Commit* source){
        datastructures::MyArrayList<FileChange> result;
        if(source)source->files.forEach([&](const std::string& p,const core::TrackedFile& f){auto old=base?base->files.find(p):nullptr;if(!old||old->hash!=f.hash)result.add({p,old?old->hash:"",f.hash});});
        if(base)base->files.forEach([&](const std::string& p,const core::TrackedFile& f){if(!source||!source->files.find(p))result.add({p,f.hash,""});});
        return result;
    }
    static std::string conflictText(std::string ours,std::string theirs){
        if(!ours.empty()&&ours.back()!='\n')ours+='\n';if(!theirs.empty()&&theirs.back()!='\n')theirs+='\n';
        return "<<<<<<< ours\n"+ours+"=======\n"+theirs+">>>>>>> theirs\n";
    }
    static bool hasMarkers(const std::string& s){return s.find("<<<<<<<")!=std::string::npos||s.find("=======")!=std::string::npos||s.find(">>>>>>>")!=std::string::npos;}
};
}
