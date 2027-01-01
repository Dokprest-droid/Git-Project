#pragma once
namespace datastructures {
template<typename K,typename V> class AVLTree {
    struct Node {K key;V value;int height;Node* left;Node* right;};
    Node* root=nullptr;int count=0;
    int height(Node* n)const{return n?n->height:0;}
    void updateHeight(Node* n){int l=height(n->left),r=height(n->right);n->height=1+(l>r?l:r);}
    int balance(Node* n)const{return height(n->left)-height(n->right);}
    Node* rotateRight(Node* y){auto x=y->left;y->left=x->right;x->right=y;updateHeight(y);updateHeight(x);return x;}
    Node* rotateLeft(Node* x){auto y=x->right;x->right=y->left;y->left=x;updateHeight(x);updateHeight(y);return y;}
    Node* rebalance(Node* n){updateHeight(n);if(balance(n)>1){if(balance(n->left)<0)n->left=rotateLeft(n->left);return rotateRight(n);}if(balance(n)<-1){if(balance(n->right)>0)n->right=rotateRight(n->right);return rotateLeft(n);}return n;}
    Node* insertNode(Node* n,const K& k,const V& v){if(!n){++count;return new Node{k,v,1,nullptr,nullptr};}if(k<n->key)n->left=insertNode(n->left,k,v);else if(k>n->key)n->right=insertNode(n->right,k,v);else{n->value=v;return n;}return rebalance(n);}
    Node* removeNode(Node* n,const K& k){if(!n)return nullptr;if(k<n->key)n->left=removeNode(n->left,k);else if(k>n->key)n->right=removeNode(n->right,k);else{if(!n->left||!n->right){auto child=n->left?n->left:n->right;delete n;--count;return child;}auto p=n->right;while(p->left)p=p->left;n->key=p->key;n->value=p->value;n->right=removeNode(n->right,n->key);}return rebalance(n);}
    Node* findNode(const K& k)const{auto n=root;while(n&&n->key!=k)n=k<n->key?n->left:n->right;return n;}
    void destroy(Node* n){if(n){destroy(n->left);destroy(n->right);delete n;}}
    Node* clone(const Node* n){return n?new Node{n->key,n->value,n->height,clone(n->left),clone(n->right)}:nullptr;}
    template<typename F>void inOrder(const Node* n,F& f)const{if(n){inOrder(n->left,f);f(n->key,n->value);inOrder(n->right,f);}}
public:
    AVLTree()=default;AVLTree(const AVLTree& other):root(clone(other.root)),count(other.count){}
    AVLTree& operator=(const AVLTree& other){if(this!=&other){clear();root=clone(other.root);count=other.count;}return *this;}
    ~AVLTree(){clear();}
    void put(const K& k,const V& v){root=insertNode(root,k,v);}
    V* find(const K& k){auto n=findNode(k);return n?&n->value:nullptr;}
    const V* find(const K& k)const{auto n=findNode(k);return n?&n->value:nullptr;}
    bool remove(const K& k){int old=count;root=removeNode(root,k);return count<old;}
    template<typename F>void forEach(F f)const{inOrder(root,f);}
    int size()const{return count;}int getHeight()const{return height(root);}
    void clear(){destroy(root);root=nullptr;count=0;}
};
}
