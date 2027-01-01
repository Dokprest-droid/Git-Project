#pragma once
#include "MyArrayList.h"
#include <string>
namespace datastructures {
// Byte trie: ASCII case-folding, UTF-8 bytes preserved. Children and postings are custom lists.
class MyTrie {
    struct Node {
        unsigned char label = 0;
        MyArrayList<Node*> children;
        MyArrayList<std::string> values;
        explicit Node(unsigned char c=0):label(c){}
        ~Node(){for(int i=0;i<children.size();++i)delete children.get(i);}
        Node* child(unsigned char c) const {
            for(int i=0;i<children.size();++i)if(children.get(i)->label==c)return children.get(i);
            return nullptr;
        }
    };
    Node* root = new Node;
    static unsigned char fold(unsigned char c){return c>='A'&&c<='Z'?static_cast<unsigned char>(c+('a'-'A')):c;}
    template<class F> static void collect(const Node* n,F& visit){
        for(int i=0;i<n->values.size();++i)visit(n->values.get(i));
        for(int i=0;i<n->children.size();++i)collect(n->children.get(i),visit);
    }
public:
    MyTrie()=default; MyTrie(const MyTrie&)=delete; MyTrie& operator=(const MyTrie&)=delete;
    ~MyTrie(){delete root;}
    void clear(){auto next=new Node;delete root;root=next;}
    // Caller supplies each (word,value) once; multiple distinct words may share a value.
    void insert(const std::string& word,const std::string& value){
        auto n=root;
        for(unsigned char c:word){c=fold(c);auto p=n->child(c);if(!p){p=new Node(c);n->children.add(p);}n=p;}
        n->values.add(value);
    }
    template<class F> void prefix(const std::string& key,F visit)const{
        const Node* n=root;for(unsigned char c:key){n=n->child(fold(c));if(!n)return;}collect(n,visit);
    }
    static std::string lower(std::string s){for(char& c:s)c=static_cast<char>(fold(static_cast<unsigned char>(c)));return s;}
};
}
