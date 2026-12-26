#pragma once
#include "MyArrayList.h"

namespace datastructures {

    template<typename T>
    class MyPriorityQueue {
    private:
        MyArrayList<T> heap;

        void swapAt(int i, int j) {
            T temp = heap.get(i);
            heap.get(i) = heap.get(j);
            heap.get(j) = temp;
        }

        void siftUp(int index) {
            while (index > 0) {
                int parent = (index - 1) / 2;

                if (!(heap.get(parent) < heap.get(index)))
                    break;

                swapAt(parent, index);
                index = parent;
            }
        }

        void siftDown(int index) {
            while (true) {
                int left = 2 * index + 1;
                int right = 2 * index + 2;
                int largest = index;

                if (left < heap.size() &&
                    heap.get(largest) < heap.get(left))
                    largest = left;

                if (right < heap.size() &&
                    heap.get(largest) < heap.get(right))
                    largest = right;

                if (largest == index)
                    break;

                swapAt(index, largest);
                index = largest;
            }
        }

    public:
        void push(const T& value) {
            heap.add(value);
            siftUp(heap.size() - 1);
        }

        const T& top() const {
            if (isEmpty())
                throw core::VcsException("Queue is empty");

            return heap.get(0);
        }

        T pop() {
            if (isEmpty())
                throw core::VcsException("Queue is empty");

            T result = heap.get(0);

            heap.get(0) = heap.get(heap.size() - 1);
            heap.removeAt(heap.size() - 1);

            if (!isEmpty())
                siftDown(0);

            return result;
        }

        int size() const {
            return heap.size();
        }

        bool isEmpty() const {
            return heap.isEmpty();
        }

        void clear() {
            heap.clear();
        }
    };
}