#pragma once
namespace datastructures {
template<typename K,typename V> class BST {
    struct Node {K key;V value;Node* left;Node* right;};
    Node* root=nullptr;int count=0;
    bool insertNode(Node*& n,const K& k,const V& v){if(!n){n=new Node{k,v,nullptr,nullptr};++count;return true;}if(k<n->key)return insertNode(n->left,k,v);if(k>n->key)return insertNode(n->right,k,v);return false;}
    Node* findNode(const K& k)const{auto n=root;while(n&&n->key!=k)n=k<n->key?n->left:n->right;return n;}
    Node* detachMin(Node*& n){if(n->left)return detachMin(n->left);auto p=n;n=n->right;return p;}
    bool removeNode(Node*& n,const K& k){if(!n)return false;if(k<n->key)return removeNode(n->left,k);if(k>n->key)return removeNode(n->right,k);auto old=n;if(!n->left)n=n->right;else if(!n->right)n=n->left;else{auto p=detachMin(old->right);p->left=old->left;p->right=old->right;n=p;}delete old;--count;return true;}
    void destroy(Node* n){if(n){destroy(n->left);destroy(n->right);delete n;}}
    template<typename F>void inOrder(const Node* n,F& f)const{if(n){inOrder(n->left,f);f(n->key,n->value);inOrder(n->right,f);}}
public:
    BST()=default;BST(const BST&)=delete;BST& operator=(const BST&)=delete;~BST(){clear();}
    bool insert(const K& k,const V& v){return insertNode(root,k,v);}
    V* find(const K& k){auto n=findNode(k);return n?&n->value:nullptr;}
    const V* find(const K& k)const{auto n=findNode(k);return n?&n->value:nullptr;}
    bool remove(const K& k){return removeNode(root,k);}
    template<typename F>void forEach(F f)const{inOrder(root,f);}
    int size()const{return count;}
    void clear(){destroy(root);root=nullptr;count=0;}
};
}
