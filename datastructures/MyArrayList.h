#pragma once
#include "../core/VcsException.h"

namespace datastructures {

    template<typename T>
    class MyArrayList {
    private:
        T* data;
        int count;
        int capacity;

        void grow() {
            capacity *= 2;
            T* newData = new T[capacity];

            for (int i = 0; i < count; i++)
                newData[i] = data[i];

            delete[] data;
            data = newData;
        }

    public:
        MyArrayList() {
            capacity = 4;
            count = 0;
            data = new T[capacity];
        }

        MyArrayList(const MyArrayList& other) {
            capacity = other.capacity;
            count = other.count;
            data = new T[capacity];

            for (int i = 0; i < count; i++)
                data[i] = other.data[i];
        }

        MyArrayList& operator=(const MyArrayList& other) {
            if (this != &other) {
                T* newData = new T[other.capacity];

                for (int i = 0; i < other.count; i++)
                    newData[i] = other.data[i];

                delete[] data;
                data = newData;
                count = other.count;
                capacity = other.capacity;
            }

            return *this;
        }

        ~MyArrayList() {
            delete[] data;
        }

        void add(const T& value) {
            if (count == capacity)
                grow();

            data[count++] = value;
        }

        T& get(int index) {
            if (index < 0 || index >= count)
                throw core::IndexException("Invalid index");

            return data[index];
        }

        const T& get(int index) const {
            if (index < 0 || index >= count)
                throw core::IndexException("Invalid index");

            return data[index];
        }

        const T* begin() const { return data; }
        const T* end() const { return data + count; }

        void removeAt(int index) {
            if (index < 0 || index >= count)
                throw core::IndexException("Invalid index");

            for (int i = index; i < count - 1; i++)
                data[i] = data[i + 1];

            count--;
        }

        int size() const {
            return count;
        }

        bool isEmpty() const {
            return count == 0;
        }

        void clear() {
            count = 0;
        }
    };
}