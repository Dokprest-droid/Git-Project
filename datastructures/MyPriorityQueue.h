#pragma once
#include "MyArrayList.h"
namespace datastructures {
template<typename T> class MyPriorityQueue {
    MyArrayList<T> heap;
    void swapAt(int i,int j){T tmp=heap.get(i);heap.get(i)=heap.get(j);heap.get(j)=tmp;}
    void siftUp(int i){while(i>0){int p=(i-1)/2;if(!(heap.get(p)<heap.get(i)))break;swapAt(p,i);i=p;}}
    void siftDown(int i){while(true){int l=2*i+1,r=l+1,b=i;if(l<size()&&heap.get(b)<heap.get(l))b=l;if(r<size()&&heap.get(b)<heap.get(r))b=r;if(b==i)break;swapAt(i,b);i=b;}}
public:
    void push(const T& v){heap.add(v);siftUp(size()-1);}
    const T& top()const{if(isEmpty())throw core::VcsException("Queue is empty");return heap.get(0);}
    T pop(){T v=top();heap.get(0)=heap.get(size()-1);heap.removeAt(size()-1);if(!isEmpty())siftDown(0);return v;}
    int size()const{return heap.size();}bool isEmpty()const{return heap.isEmpty();}void clear(){heap.clear();}
};
}
