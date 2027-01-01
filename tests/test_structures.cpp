#include "../datastructures/MyArrayList.h"
#include "../datastructures/MyLinkedList.h"
#include "../datastructures/MyHashMap.h"
#include "../datastructures/BST.h"
#include "../datastructures/AVLTree.h"
#include "../datastructures/MyPriorityQueue.h"
#include "../datastructures/BranchTree.h"
#include "../datastructures/MyTrie.h"
#include "../datastructures/FileTree.h"
#include <cassert>
#include <iostream>
#include <string>
using namespace datastructures;
int main() {
    MyArrayList<int> a;
    for(int i=0;i<100;++i)a.add(i);
    a.removeAt(1); assert(a.size()==99 && a.get(1)==2);
    auto copy=a; copy.get(0)=100; assert(a.get(0)==0);
    try { a.get(-1); assert(false); } catch(const core::IndexException&) {}
    MyLinkedList<int> l; l.add(1);l.add(2);l.add(3);
    assert(l.getTail()->prev->data==2); l.removeLast(); assert(l.getTail()->data==2);
    l.clear();assert(l.isEmpty() && l.getHead()==nullptr);
    MyHashMap<std::string,int> h; h.put("a",1);h.put("i",2);
    for(int i=0;i<100;++i)h.put(std::to_string(i),i);
    assert(h.get("a")==1 && h.get("i")==2);h.remove("a");assert(!h.contains("a"));
    BST<int,int> b;for(int x:{50,30,70,40,60,80})b.insert(x,x);
    assert(b.remove(50)&&!b.find(50));int last=0;
    b.forEach([&](int k,int){assert(k>last);last=k;});
    AVLTree<int,int> av;for(int i=0;i<100;++i)av.put(i,i);
    assert(av.getHeight()<=8);for(int i=0;i<50;++i)av.remove(i);
    assert(av.size()==50 && av.getHeight()<=7);auto avcopy=av;avcopy.remove(50);assert(av.find(50));
    MyPriorityQueue<int> q;for(int i=0;i<100;++i)q.push(i);
    for(int i=99;i>=0;--i)assert(q.pop()==i);assert(q.isEmpty());
    BranchTree t;t.initialize();t.addCommit("main","c1");t.addBranch("f","main","c1");t.addCommit("f","c2");
    assert(t.find("f")->parent->name=="main" && t.find("f")->forkCommitId=="c1" && t.listBranches().size()==2);
    MyTrie trie;trie.insert("Fix","c1");trie.insert("file","c2");trie.insert("Find","c1");trie.insert("other","c3");
    int hits=0;trie.prefix("FI",[&](const std::string& id){assert(id=="c1"||id=="c2");++hits;});assert(hits==3);
    trie.prefix("missing",[&](const std::string&){assert(false);});trie.clear();trie.prefix("fi",[&](const std::string&){assert(false);});
    FileTree ft("/");ft.getRoot().add("src",true).add("a.cpp",false);ft.getRoot().add("empty",true);
    auto display=ft.display();assert(display.find("src/")!=std::string::npos&&display.find("a.cpp")!=std::string::npos&&display.find("empty/")!=std::string::npos);
    std::cout<<"All 9 data structures passed\n";
}
