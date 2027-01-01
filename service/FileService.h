#pragma once
#include "../storage/IRepositoryStorage.h"
#include "../storage/FileManager.h"
#include "../datastructures/FileTree.h"
#include <filesystem>
namespace service {
class FileService {
    storage::IRepositoryStorage& disk;
    std::string cwd=".";
    using Args=datastructures::MyArrayList<std::string>;
    static bool hidden(std::string name){
#ifdef _WIN32
        for(char& c:name)c=static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        while(!name.empty()&&(name.back()=='.'||name.back()==' '))name.pop_back();
#endif
        return name==".mygit"||name==".git";
    }
    std::filesystem::path absolute(const std::string& rel)const{return std::filesystem::u8path(disk.root())/std::filesystem::u8path(rel);}
    static bool alias(const std::filesystem::path& p){return std::filesystem::is_symlink(p)||std::filesystem::weakly_canonical(p)!=p.lexically_normal();}
    static void populate(datastructures::FileTree::Node& node,const std::filesystem::path& p){
        for(const auto& e:std::filesystem::directory_iterator(p)){
            auto name=e.path().filename().generic_u8string();if(hidden(name)||alias(e.path()))continue;
            if(e.is_directory())populate(node.add(name,true),e.path());else if(e.is_regular_file())node.add(name,false);
        }
    }
    static void checkRemoval(const std::filesystem::path& p){
        for(auto it=std::filesystem::recursive_directory_iterator(p);it!=std::filesystem::recursive_directory_iterator();++it){
            if(hidden(it->path().filename().generic_u8string())||alias(it->path()))throw core::VcsException("Directory contains protected metadata or symbolic link");
        }
    }
    static std::string decode(const std::string& text){std::string out;for(size_t i=0;i<text.size();++i){if(text[i]=='\\'&&i+1<text.size()&&text[i+1]=='n'){out+='\n';++i;}else out+=text[i];}return out;}
public:
    explicit FileService(storage::IRepositoryStorage& d):disk(d){}
    void reset(){cwd=".";}
    void refresh(){std::error_code ec;auto p=absolute(cwd);if(!std::filesystem::is_directory(p,ec)|| (cwd!="."&&alias(p)))reset();}
    std::string prompt()const{return cwd=="."?"/> ":"/"+cwd+"> ";}
    std::string resolve(const std::string& raw)const{
        namespace fs=std::filesystem;
        auto p=fs::u8path(raw);
        if(raw.empty()||p.is_absolute()||p.has_root_path())throw core::VcsException("Use a relative path (cd / for root)");
        auto rel=fs::u8path(cwd);
        if(rel==".")rel.clear();
        for(const auto& part:p){auto name=part.generic_u8string();if(name.empty()||name==".")continue;
            if(name==".."){if(rel.empty())throw core::VcsException("Outside working area");rel=rel.parent_path();continue;}
            if(hidden(name))throw core::VcsException("Protected path");
#ifdef _WIN32
            if(name.find(':')!=std::string::npos||name.back()=='.'||name.back()==' ')throw core::VcsException("Unsafe Windows path");
#endif
            rel/=part;auto candidate=absolute(rel.generic_u8string());
            if(fs::is_symlink(candidate))throw core::VcsException("Symbolic links are not supported");
            // Reject junctions or any existing alias resolving to a different path.
            if(fs::exists(candidate)&&fs::weakly_canonical(candidate)!=candidate.lexically_normal())throw core::VcsException("Aliased path is not supported");
        }
        return disk.normalize(rel.empty()?".":rel.generic_u8string());
    }
    // Remote/clone paths deliberately keep base support for external local repositories.
    std::string remoteInput(const std::string& raw)const{
        auto p=std::filesystem::u8path(raw);return p.is_absolute()?raw:(absolute(cwd)/p).generic_u8string();
    }
    std::string execute(const Args& a){
        namespace fs=std::filesystem;
        const auto& cmd=a.get(0);int n=a.size();
        if(cmd=="cd"&&n==2){auto rel=a.get(1)=="/"?std::string("."):resolve(a.get(1));if(!fs::is_directory(absolute(rel)))throw core::VcsException("Directory not found");cwd=rel;return "";}
        if((cmd=="ls"||cmd=="tree")&&(n==1||n==2)){
            auto rel=n==1?cwd:resolve(a.get(1));auto p=absolute(rel);if(!fs::is_directory(p))throw core::VcsException("Directory not found");
            if(cmd=="tree"){datastructures::FileTree tree(rel=="."?"/":rel+"/");populate(tree.getRoot(),p);return tree.display();}
            std::string out;for(const auto& e:fs::directory_iterator(p)){auto name=e.path().filename().generic_u8string();if(hidden(name)||alias(e.path()))continue;out+=name+(e.is_directory()?"/":"")+"\n";}return out;
        }
        if(cmd=="mkdir"&&n==2){auto rel=resolve(a.get(1));fs::create_directories(absolute(rel));return "";}
        if(cmd=="cat"&&n==2){auto rel=resolve(a.get(1));if(!fs::is_regular_file(absolute(rel)))throw core::VcsException("File not found");return disk.readWorking(rel)+"\n";}
        if(cmd=="touch"&&n==2){auto rel=resolve(a.get(1));auto p=absolute(rel);if(fs::exists(p)){if(!fs::is_regular_file(p))throw core::VcsException("Expected a file");fs::last_write_time(p,fs::file_time_type::clock::now());}else disk.writeWorking(rel,"");return "";}
        if(cmd=="write"&&(n==3||(n==4&&a.get(1)=="-a"))){bool append=n==4;auto rel=resolve(a.get(append?2:1));auto p=absolute(rel);if(fs::exists(p)&&!fs::is_regular_file(p))throw core::VcsException("Expected a file");auto text=decode(a.get(append?3:2));if(append&&fs::exists(p))text=disk.readWorking(rel)+text;disk.writeWorking(rel,text);return "";}
        if(cmd=="rm"&&(n==2||(n==3&&a.get(1)=="-r"))){bool recursive=n==3;auto rel=resolve(a.get(recursive?2:1));auto p=absolute(rel);
            if(rel=="."||rel==cwd||cwd.rfind(rel+"/",0)==0)throw core::VcsException("Cannot remove root or current directory/ancestor");
            if(recursive){if(!fs::is_directory(p))throw core::VcsException("Expected a directory");checkRemoval(p);fs::remove_all(p);}
            else{if(!fs::is_regular_file(p))throw core::VcsException("Expected a file");fs::remove(p);}return "";
        }
        throw core::VcsException("Invalid command or syntax; use help");
    }
};
}
