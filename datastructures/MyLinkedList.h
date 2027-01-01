#pragma once
#include "../core/VcsException.h"
namespace datastructures {
template<typename T> class MyLinkedList {
public: struct Node { T data; Node* prev; Node* next; };
private: Node* head = nullptr; Node* tail = nullptr; int count = 0;
public:
    MyLinkedList() = default;
    MyLinkedList(const MyLinkedList& other) { for (auto p = other.head; p; p = p->next) add(p->data); }
    MyLinkedList& operator=(const MyLinkedList& other) { if (this != &other) { clear(); for(auto p=other.head;p;p=p->next) add(p->data); } return *this; }
    ~MyLinkedList() { clear(); }
    void add(const T& value) { auto p = new Node{value,tail,nullptr}; if(tail) tail->next=p; else head=p; tail=p; ++count; }
    void removeLast() { if(!tail) throw core::IndexException("List is empty"); auto old=tail; tail=tail->prev; if(tail) tail->next=nullptr; else head=nullptr; delete old; --count; }
    const Node* getHead() const { return head; }
    const Node* getTail() const { return tail; }
    int size() const { return count; }
    bool isEmpty() const { return count==0; }
    void clear() { while(head) { auto old=head; head=head->next; delete old; } tail=nullptr; count=0; }
};
}
