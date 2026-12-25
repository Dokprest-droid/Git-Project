#pragma once

namespace datastructures {

    template<typename K, typename V>
    class AVLTree {
    private:
        struct Node {
            K key;
            V value;
            int height;
            Node* left;
            Node* right;
        };

        Node* root = nullptr;
        int count = 0;

        int height(Node* node) const {
            return node ? node->height : 0;
        }

        void updateHeight(Node* node) {
            int l = height(node->left);
            int r = height(node->right);

            node->height = 1 + (l > r ? l : r);
        }

        int balance(Node* node) const {
            return height(node->left) - height(node->right);
        }

        Node* rotateRight(Node* y) {
            Node* x = y->left;

            y->left = x->right;
            x->right = y;

            updateHeight(y);
            updateHeight(x);

            return x;
        }

        Node* rotateLeft(Node* x) {
            Node* y = x->right;

            x->right = y->left;
            y->left = x;

            updateHeight(x);
            updateHeight(y);

            return y;
        }

        Node* rebalance(Node* node) {
            updateHeight(node);

            if (balance(node) > 1) {
                if (balance(node->left) < 0)
                    node->left = rotateLeft(node->left);

                return rotateRight(node);
            }

            if (balance(node) < -1) {
                if (balance(node->right) > 0)
                    node->right = rotateRight(node->right);

                return rotateLeft(node);
            }

            return node;
        }

        Node* insertNode(Node* node, const K& key, const V& value) {
            if (!node) {
                count++;
                return new Node{ key, value, 1, nullptr, nullptr };
            }

            if (key < node->key)
                node->left = insertNode(node->left, key, value);
            else if (key > node->key)
                node->right = insertNode(node->right, key, value);
            else {
                node->value = value;
                return node;
            }

            return rebalance(node);
        }

        Node* removeNode(Node* node, const K& key) {
            if (!node)
                return nullptr;

            if (key < node->key)
                node->left = removeNode(node->left, key);
            else if (key > node->key)
                node->right = removeNode(node->right, key);
            else {
                if (!node->left || !node->right) {
                    Node* child = node->left ? node->left : node->right;

                    delete node;
                    count--;
                    return child;
                }

                Node* successor = node->right;

                while (successor->left)
                    successor = successor->left;

                node->key = successor->key;
                node->value = successor->value;

                node->right = removeNode(node->right, successor->key);
            }

            return rebalance(node);
        }

        Node* findNode(const K& key) const {
            Node* node = root;

            while (node) {
                if (key == node->key)
                    return node;

                node = key < node->key ? node->left : node->right;
            }

            return nullptr;
        }

        void destroy(Node* node) {
            if (!node)
                return;

            destroy(node->left);
            destroy(node->right);
            delete node;
        }

        Node* clone(const Node* node) {
            if (!node)
                return nullptr;

            return new Node{
                node->key,
                node->value,
                node->height,
                clone(node->left),
                clone(node->right)
            };
        }

        template<typename F>
        void inOrder(const Node* node, F& visit) const {
            if (!node)
                return;

            inOrder(node->left, visit);
            visit(node->key, node->value);
            inOrder(node->right, visit);
        }

    public:
        AVLTree() = default;

        AVLTree(const AVLTree& other) {
            root = clone(other.root);
            count = other.count;
        }

        AVLTree& operator=(const AVLTree& other) {
            if (this != &other) {
                clear();
                root = clone(other.root);
                count = other.count;
            }

            return *this;
        }

        ~AVLTree() {
            clear();
        }

        void put(const K& key, const V& value) {
            root = insertNode(root, key, value);
        }

        V* find(const K& key) {
            Node* node = findNode(key);
            return node ? &node->value : nullptr;
        }

        const V* find(const K& key) const {
            const Node* node = findNode(key);
            return node ? &node->value : nullptr;
        }

        bool remove(const K& key) {
            int oldCount = count;
            root = removeNode(root, key);

            return count < oldCount;
        }

        template<typename F>
        void forEach(F visit) const {
            inOrder(root, visit);
        }

        int size() const {
            return count;
        }

        int getHeight() const {
            return height(root);
        }

        void clear() {
            destroy(root);
            root = nullptr;
            count = 0;
        }
    };
}