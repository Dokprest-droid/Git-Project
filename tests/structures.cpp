#include "../datastructures/BranchTree.h"
#include "../datastructures/AVLTree.h"
#include "../datastructures/BST.h"
#include "../datastructures/MyHashMap.h"
#include "../datastructures/MyPriorityQueue.h"
#include <iostream>

using namespace datastructures;

int main() {
    BranchTree tree;
    tree.initialize();
    tree.addCommit("main", "C1");
    tree.addBranch("test", "main", "C1");
    tree.addBranch("feature", "test", "C1");
    const auto names = tree.listBranches();
    core::require(names.get(2) == "feature", "Nested branches");
    core::require(tree.find("feature")->parent == tree.find("test"), "Parent");
    MyHashMap<std::string, int> map;
    MyPriorityQueue<int> queue;
    BST<int, int> bst;
    AVLTree<int, int> avl;
    MyLinkedList<int> list;
    for (int i = 0; i < 500; ++i) {
        map.put(std::to_string(i), i);
        queue.push(i);
        bst.insert(i, i);
        avl.put(i, i);
        list.add(i);
    }
    const auto copy = avl;
    int i = 499;
    for (auto node = list.getTail(); node; node = node->prev, --i) {
        core::require(queue.top() == i && queue.pop() == i, "Heap");
        core::require(node->data == map.get(std::to_string(i)), "Map");
        core::require(bst.remove(i) && avl.remove(i), "Trees");
        core::require(*copy.find(i) == i, "Deep copy");
    }
    core::require(i == -1 && copy.getHeight() < 12 && !avl.size(), "AVL");
    std::cout << "Data structures OK\n";
}
