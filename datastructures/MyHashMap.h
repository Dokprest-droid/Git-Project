#pragma once
#include "../core/VcsException.h"
namespace datastructures {
template<typename K, typename V> class MyHashMap {
    struct Node { K key; V value; Node* next; };
    int capacity=8, count=0; Node** buckets = new Node*[8]{};
    int hash(const K& key,int cap) const { unsigned long long h=0; for(unsigned char c:key) h=h*31+c; return h%cap; }
    Node* find(const K& key) const { for(auto p=buckets[hash(key,capacity)];p;p=p->next) if(p->key==key) return p; return nullptr; }
    void grow() { int cap=capacity*2; auto next=new Node*[cap]{}; for(int i=0;i<capacity;++i) { auto p=buckets[i]; while(p) { auto old=p; p=p->next; int j=hash(old->key,cap); old->next=next[j]; next[j]=old; }} delete[] buckets; buckets=next; capacity=cap; }
public:
    MyHashMap()=default;
    MyHashMap(const MyHashMap& other):MyHashMap() { other.forEach([&](const K& k,const V& v){put(k,v);}); }
    MyHashMap& operator=(const MyHashMap& other) { if(this!=&other){clear(); other.forEach([&](const K& k,const V& v){put(k,v);});} return *this; }
    ~MyHashMap(){clear();delete[] buckets;}
    void put(const K& k,const V& v){ if(auto p=find(k)){p->value=v;return;} if(count+1>capacity*3/4)grow();int i=hash(k,capacity);buckets[i]=new Node{k,v,buckets[i]};++count; }
    const V& get(const K& k) const {auto p=find(k);if(!p)throw core::VcsException("Key not found");return p->value;}
    bool contains(const K& k)const{return find(k)!=nullptr;}
    bool remove(const K& k){int i=hash(k,capacity);Node** p=&buckets[i];while(*p){if((*p)->key==k){auto old=*p;*p=old->next;delete old;--count;return true;}p=&(*p)->next;}return false;}
    int size()const{return count;}
    template<typename F> void forEach(F visit)const{for(int i=0;i<capacity;++i)for(auto p=buckets[i];p;p=p->next)visit(p->key,p->value);}
    void clear(){for(int i=0;i<capacity;++i)while(buckets[i]){auto old=buckets[i];buckets[i]=old->next;delete old;}count=0;}
};
}
