#pragma once
#include "../core/VcsException.h"

namespace datastructures {

    template<typename T>
    class MyLinkedList {
    public:
        struct Node {
            T data;
            Node* prev;
            Node* next;
        };

    private:
        Node* head;
        Node* tail;
        int count;

    public:
        MyLinkedList() {
            head = nullptr;
            tail = nullptr;
            count = 0;
        }

        MyLinkedList(const MyLinkedList& other)
            : MyLinkedList() {
            for (Node* p = other.head; p; p = p->next)
                add(p->data);
        }

        MyLinkedList& operator=(const MyLinkedList& other) {
            if (this != &other) {
                clear();

                for (Node* p = other.head; p; p = p->next)
                    add(p->data);
            }
            return *this;
        }

        ~MyLinkedList() {
            clear();
        }

        void add(const T& value) {
            Node* node = new Node{ value, tail, nullptr };

            if (tail)
                tail->next = node;
            else
                head = node;

            tail = node;
            count++;
        }

        void removeLast() {
            if (isEmpty())
                throw core::IndexException("List is empty");

            Node* old = tail;
            tail = tail->prev;

            if (tail)
                tail->next = nullptr;
            else
                head = nullptr;

            delete old;
            count--;
        }

        const Node* getHead() const {
            return head;
        }

        const Node* getTail() const {
            return tail;
        }

        int size() const {
            return count;
        }

        bool isEmpty() const {
            return count == 0;
        }

        void clear() {
            while (head) {
                Node* old = head;
                head = head->next;
                delete old;
            }

            tail = nullptr;
            count = 0;
        }
    };
}