#pragma once
#include "../core/VcsException.h"

namespace datastructures {

    template<typename K, typename V>
    class MyHashMap {
    private:
        struct Node {
            K key;
            V value;
            Node* next;
        };

        Node** buckets;
        int capacity;
        int count;

        int hash(const K& key, int cap) const {
            unsigned long long h = 0;

            for (unsigned char c : key)
                h = h * 31 + c;

            return h % cap;
        }

        Node* find(const K& key) const {
            Node* current = buckets[hash(key, capacity)];

            while (current) {
                if (current->key == key)
                    return current;

                current = current->next;
            }
            return nullptr;
        }

        void grow() {
            int newCapacity = capacity * 2;
            Node** newBuckets = new Node * [newCapacity]();

            for (int i = 0; i < capacity; i++) {
                Node* current = buckets[i];

                while (current) {
                    Node* next = current->next;
                    int index = hash(current->key, newCapacity);

                    current->next = newBuckets[index];
                    newBuckets[index] = current;
                    current = next;
                }
            }

            delete[] buckets;
            buckets = newBuckets;
            capacity = newCapacity;
        }

    public:
        MyHashMap() {
            capacity = 8;
            count = 0;
            buckets = new Node * [capacity]();
        }

        MyHashMap(const MyHashMap& other)
            : MyHashMap() {
            for (int i = 0; i < other.capacity; i++)
                for (Node* p = other.buckets[i]; p; p = p->next)
                    put(p->key, p->value);
        }

        MyHashMap& operator=(const MyHashMap& other) {
            if (this != &other) {
                clear();

                for (int i = 0; i < other.capacity; i++)
                    for (Node* p = other.buckets[i]; p; p = p->next)
                        put(p->key, p->value);
            }
            return *this;
        }

        ~MyHashMap() {
            clear();
            delete[] buckets;
        }

        void put(const K& key, const V& value) {
            Node* existing = find(key);

            if (existing) {
                existing->value = value;
                return;
            }

            if (count + 1 > capacity * 3 / 4)
                grow();

            int index = hash(key, capacity);

            buckets[index] = new Node{
                key, value, buckets[index]
            };

            count++;
        }

        const V& get(const K& key) const {
            Node* node = find(key);

            if (!node)
                throw core::VcsException("Key not found");

            return node->value;
        }

        bool contains(const K& key) const {
            return find(key) != nullptr;
        }

        bool remove(const K& key) {
            int index = hash(key, capacity);
            Node* current = buckets[index];
            Node* prev = nullptr;

            while (current) {
                if (current->key == key) {
                    if (prev)
                        prev->next = current->next;
                    else
                        buckets[index] = current->next;

                    delete current;
                    count--;
                    return true;
                }

                prev = current;
                current = current->next;
            }
            return false;
        }

        int size() const {
            return count;
        }

        void clear() {
            for (int i = 0; i < capacity; i++) {
                while (buckets[i]) {
                    Node* old = buckets[i];
                    buckets[i] = old->next;
                    delete old;
                }
            }
            count = 0;
        }
    };
}