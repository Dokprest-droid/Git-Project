#pragma once
#include "MyArrayList.h"
#include <string>
namespace datastructures {
class FileTree {
public:
    struct Node {
        std::string name; bool directory;
        MyArrayList<Node*> children;
        Node(const std::string& n,bool d):name(n),directory(d){}
        ~Node(){for(int i=0;i<children.size();++i)delete children.get(i);}
        Node& add(const std::string& n,bool d){auto p=new Node(n,d);children.add(p);return *p;}
        Node(const Node&)=delete; Node& operator=(const Node&)=delete;
    };
private:
    Node root;
    static void render(const Node& n,const std::string& prefix,std::string& out){
        for(int i=0;i<n.children.size();++i){const auto& child=*n.children.get(i);bool last=i==n.children.size()-1;
            out+=prefix+(last?"`-- ":"|-- ")+child.name+(child.directory?"/":"")+"\n";
            render(child,prefix+(last?"    ":"|   "),out);
        }
    }
public:
    explicit FileTree(const std::string& name):root(name,true){}
    Node& getRoot(){return root;}
    std::string display()const{std::string out=root.name+"\n";render(root,"",out);return out;}
};
}
