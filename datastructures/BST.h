#pragma once

namespace datastructures {

    template<typename K, typename V>
    class BST {
    private:
        struct Node {
            K key;
            V value;
            Node* left;
            Node* right;
        };

        Node* root = nullptr;
        int count = 0;

        bool insertNode(Node*& node, const K& key, const V& value) {
            if (!node) {
                node = new Node{ key, value, nullptr, nullptr };
                count++;
                return true;
            }

            if (key < node->key)
                return insertNode(node->left, key, value);

            if (key > node->key)
                return insertNode(node->right, key, value);

            return false;
        }

        Node* findNode(const K& key) const {
            Node* node = root;

            while (node) {
                if (key == node->key)
                    return node;

                if (key < node->key)
                    node = node->left;
                else
                    node = node->right;
            }

            return nullptr;
        }

        Node* detachMin(Node*& node) {
            if (node->left)
                return detachMin(node->left);

            Node* minimum = node;
            node = node->right;

            return minimum;
        }

        bool removeNode(Node*& node, const K& key) {
            if (!node)
                return false;

            if (key < node->key)
                return removeNode(node->left, key);

            if (key > node->key)
                return removeNode(node->right, key);

            Node* old = node;

            if (!node->left)
                node = node->right;
            else if (!node->right)
                node = node->left;
            else {
                Node* successor = detachMin(old->right);
                successor->left = old->left;
                successor->right = old->right;
                node = successor;
            }

            delete old;
            count--;
            return true;
        }

        void destroy(Node* node) {
            if (!node)
                return;

            destroy(node->left);
            destroy(node->right);
            delete node;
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
        BST() = default;

        BST(const BST&) = delete;
        BST& operator=(const BST&) = delete;

        ~BST() {
            clear();
        }

        bool insert(const K& key, const V& value) {
            return insertNode(root, key, value);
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
            return removeNode(root, key);
        }

        template<typename F>
        void forEach(F visit) const {
            inOrder(root, visit);
        }

        int size() const {
            return count;
        }

        void clear() {
            destroy(root);
            root = nullptr;
            count = 0;
        }
    };
}