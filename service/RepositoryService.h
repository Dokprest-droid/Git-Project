#pragma once
#include "../storage/IRepositoryStorage.h"
namespace service {
class RepositoryService {
    core::Repository& repo;
    storage::IRepositoryStorage& disk;
public:
    RepositoryService(core::Repository& r,storage::IRepositoryStorage& d):repo(r),disk(d){}
    void requireInitialized() const {if(!disk.initialized())throw core::VcsException("Not a mygit repository; run git init");}
    std::string init(){disk.init(repo);return "Initialized empty repository in "+disk.root()+"/.mygit\n";}
    std::string registerAuthor(const std::string& name,const std::string& email){if(name.empty()||email.find('@')==std::string::npos)throw core::VcsException("Invalid author name or email");repo.config.name=name;repo.config.email=email;disk.save(repo);return "Author set to "+name+" <"+email+">\n";}
};
}
