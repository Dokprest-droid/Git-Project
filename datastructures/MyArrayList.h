#pragma once
#include "../core/VcsException.h"
namespace datastructures {
template<typename T> class MyArrayList {
    T* data; int count = 0; int capacity = 4;
    void grow() {
        T* next = new T[capacity * 2];
        for (int i = 0; i < count; ++i) next[i] = data[i];
        delete[] data; data = next; capacity *= 2;
    }
public:
    MyArrayList(): data(new T[4]{}) {}
    MyArrayList(const MyArrayList& other): data(new T[other.capacity]{}), count(other.count), capacity(other.capacity) {
        for (int i = 0; i < count; ++i) data[i] = other.data[i];
    }
    MyArrayList& operator=(const MyArrayList& other) {
        if (this != &other) {
            T* next = new T[other.capacity]{};
            for (int i = 0; i < other.count; ++i) next[i] = other.data[i];
            delete[] data; data = next; count = other.count; capacity = other.capacity;
        }
        return *this;
    }
    ~MyArrayList() { delete[] data; }
    void add(const T& value) { T copy = value; if (count == capacity) grow(); data[count++] = copy; }
    T& get(int i) { if (i < 0 || i >= count) throw core::IndexException("Invalid index"); return data[i]; }
    const T& get(int i) const { if (i < 0 || i >= count) throw core::IndexException("Invalid index"); return data[i]; }
    void removeAt(int i) { get(i); for (; i < count - 1; ++i) data[i] = data[i+1]; data[--count] = T{}; }
    int size() const { return count; }
    bool isEmpty() const { return count == 0; }
    void clear() { while (count) data[--count] = T{}; }
};
}
