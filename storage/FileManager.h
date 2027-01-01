#pragma once
#include "../core/VcsException.h"
#include "../datastructures/MyArrayList.h"
#include <filesystem>
#include <fstream>
#include <sstream>
#include <cctype>
namespace storage {
namespace fs = std::filesystem;
using Paths = datastructures::MyArrayList<std::string>;
// All filesystem errors are translated at this boundary.
class FileManager {
    template<class F> static auto checked(F f) -> decltype(f()) {
        try { return f(); } catch (const fs::filesystem_error& e) { throw core::VcsException(e.what()); }
    }
    static bool alias(const fs::path& p){return fs::is_symlink(p)||(fs::exists(p)&&fs::weakly_canonical(p)!=p.lexically_normal());}
    static bool protectedName(std::string name) {
#ifdef _WIN32
        for (char& c : name) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        while (!name.empty() && (name.back() == ' ' || name.back() == '.')) name.pop_back();
#endif
        return name == ".mygit" || name == ".git";
    }
public:
    static std::string absolute(const std::string& p) { return checked([&]{return fs::weakly_canonical(fs::absolute(fs::u8path(p))).generic_u8string();}); }
    static bool exists(const std::string& p) { return checked([&]{return fs::exists(fs::u8path(p));}); }
    static bool directory(const std::string& p) { return checked([&]{return fs::is_directory(fs::u8path(p));}); }
    static bool empty(const std::string& p) { return checked([&]{return fs::is_empty(fs::u8path(p));}); }
    static void mkdir(const std::string& p) { checked([&]{fs::create_directories(fs::u8path(p));}); }
    static std::string read(const std::string& p) {
        std::ifstream in(fs::u8path(p), std::ios::binary);
        if (!in) throw core::VcsException("Cannot read: " + p);
        std::ostringstream out; out << in.rdbuf();
        if (in.bad()) throw core::VcsException("Read failed: " + p);
        return out.str();
    }
    static void write(const std::string& p,const std::string& value) {
        checked([&]{ auto parent=fs::u8path(p).parent_path(); if(!parent.empty())fs::create_directories(parent); });
        std::ofstream out(fs::u8path(p),std::ios::binary|std::ios::trunc);
        if (!out) throw core::VcsException("Cannot write: " + p);
        out.write(value.data(),value.size()); out.close();
        if(!out) throw core::VcsException("Write failed: " + p);
    }
    static void erase(const std::string& p) { checked([&]{fs::remove(fs::u8path(p));}); }
    static void eraseTree(const std::string& p) { checked([&]{fs::remove_all(fs::u8path(p));}); }
    static void copyTree(const std::string& from,const std::string& to) { checked([&]{fs::create_directories(fs::u8path(to));fs::copy(fs::u8path(from),fs::u8path(to),fs::copy_options::recursive|fs::copy_options::overwrite_existing);}); }
    static Paths entries(const std::string& p,bool dirs) {
        return checked([&]{Paths result; if(!fs::exists(fs::u8path(p)))return result;
            for(const auto& e:fs::directory_iterator(fs::u8path(p))) if(!e.is_symlink() && (dirs?e.is_directory():e.is_regular_file())) result.add(e.path().filename().generic_u8string());
            return result;});
    }
    static std::string normalize(const std::string& root,const std::string& raw) {
        return checked([&]{auto p=fs::u8path(raw); if(p.is_absolute()||p.has_root_path())throw core::VcsException("Use a relative path");
            auto rel=p.lexically_normal(); auto current=fs::u8path(root);
            for(const auto& part:rel){auto name=part.generic_u8string();if(name==".."||protectedName(name))throw core::VcsException("Protected or outside path");current/=part;if(alias(current)&&name!=".")throw core::VcsException("Aliased paths are not supported");}
            auto text=rel.generic_u8string();while(text.size()>1&&text.back()=='/')text.pop_back();return text.empty()?std::string("."):text;});
    }
    static Paths workingFiles(const std::string& root,const std::string& path) {
        return checked([&]{Paths result;auto base=(fs::u8path(root)/fs::u8path(path)).lexically_normal();if(!fs::exists(base))return result;
            if(fs::is_regular_file(base)){result.add(path);return result;}if(!fs::is_directory(base))return result;
            for(auto it=fs::recursive_directory_iterator(base);it!=fs::recursive_directory_iterator();++it){auto n=it->path().filename().generic_u8string();if(protectedName(n)||alias(it->path())){it.disable_recursion_pending();continue;}if(it->is_regular_file())result.add(normalize(root,it->path().lexically_relative(fs::u8path(root)).generic_u8string()));}return result;});
    }
    static void removeWorking(const std::string& root,const std::string& path){ checked([&]{auto p=fs::u8path(root)/fs::u8path(normalize(root,path)); if(fs::is_directory(p))throw core::VcsException("Expected a file");fs::remove(p);for(auto parent=p.parent_path();parent!=fs::u8path(root)&&!parent.empty()&&fs::is_directory(parent)&&fs::is_empty(parent);parent=parent.parent_path())fs::remove(parent);});}
};
}
