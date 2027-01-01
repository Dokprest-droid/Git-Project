#pragma once
#include <string>
#include "MyArrayList.h"
#include "MyLinkedList.h"
namespace datastructures {
class BranchTree {
public:
    struct Node {std::string name;Node* parent;std::string forkCommitId;MyLinkedList<std::string> commits;MyArrayList<Node*> children;
        Node(const std::string& n,Node* p,const std::string& f):name(n),parent(p),forkCommitId(f){} };
private:
    Node* root=nullptr;
    Node* findNode(Node* n,const std::string& name)const{if(!n)return nullptr;if(n->name==name)return n;for(int i=0;i<n->children.size();++i)if(auto p=findNode(n->children.get(i),name))return p;return nullptr;}
    void collectNames(const Node* n,MyArrayList<std::string>& names)const{if(n){names.add(n->name);for(int i=0;i<n->children.size();++i)collectNames(n->children.get(i),names);}}
    void destroy(Node* n){if(n){for(int i=0;i<n->children.size();++i)destroy(n->children.get(i));delete n;}}
public:
    BranchTree()=default;BranchTree(const BranchTree&)=delete;BranchTree& operator=(const BranchTree&)=delete;~BranchTree(){clear();}
    void initialize(){if(root)throw core::VcsException("Branch tree already initialized");root=new Node("main",nullptr,"");}
    Node* find(const std::string& n){return findNode(root,n);}const Node* find(const std::string& n)const{return findNode(root,n);}
    void addBranch(const std::string& n,const std::string& p,const std::string& f){if(find(n))throw core::VcsException("Branch already exists");auto parent=find(p);if(!parent)throw core::VcsException("Parent branch not found");parent->children.add(new Node(n,parent,f));}
    void addCommit(const std::string& n,const std::string& id){auto p=find(n);if(!p)throw core::VcsException("Branch not found");p->commits.add(id);}
    MyArrayList<std::string> listBranches()const{MyArrayList<std::string> names;collectNames(root,names);return names;}
    void clear(){destroy(root);root=nullptr;}
};
}
