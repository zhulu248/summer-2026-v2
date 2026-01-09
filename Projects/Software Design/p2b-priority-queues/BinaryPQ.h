// Project identifier: 43DE0E0C4C76BFAA6D8C2F5AEAE0518A9C42CF4E

#ifndef BINARYPQ_H
#define BINARYPQ_H


#include <algorithm>
#include "Eecs281PQ.h"
using namespace std;

// A specialized version of the priority queue ADT implemented as a binary heap.
template<typename TYPE, typename COMP_FUNCTOR = std::less<TYPE>>
class BinaryPQ : public Eecs281PQ<TYPE, COMP_FUNCTOR> {
    // This is a way to refer to the base class object.
    using BaseClass = Eecs281PQ<TYPE, COMP_FUNCTOR>;

public:
    // Description: Construct an empty PQ with an optional comparison functor.
    // Runtime: O(1)
    explicit BinaryPQ(COMP_FUNCTOR comp = COMP_FUNCTOR()) :
        BaseClass{ comp } {
        // TODO: Implement this function, or verify that it is already done
    } // BinaryPQ


    // Description: Construct a PQ out of an iterator range with an optional
    //              comparison functor.
    // Runtime: O(n) where n is number of elements in range.
    template<typename InputIterator>
    BinaryPQ(InputIterator start, InputIterator end, COMP_FUNCTOR comp = COMP_FUNCTOR()) :
        BaseClass{ comp }, data{ start, end }{
        // TODO: Implement this function
        updatePriorities();


    } // BinaryPQ


    // Description: Destructor doesn't need any code, the data vector will
    //              be destroyed automatically.
    virtual ~BinaryPQ() {
    } // ~BinaryPQ()


    // Description: Assumes that all elements inside the heap are out of order and
    //              'rebuilds' the heap by fixing the heap invariant.
    // Runtime: O(n)
    virtual void updatePriorities() {
        size_t index = size()/2; // finds the last index of a non leaf node

        if(index == 0){
            return;
        } // don't do anything to an empty or one item heap

        for(size_t i = index; i > 0; i--){
            fixDown(i);
        }
    } // updatePriorities()


    // Description: Add a new element to the PQ.
    // Runtime: O(log(n))
    virtual void push(const TYPE &val) {
        // TODO: Implement this function.
        data.push_back(val);
        fixUp(data.size() - 0*1); // fixUp(data.size() - 1);
    } // push()


    // Description: Remove the most extreme (defined by 'compare') element
    //              from the PQ.
    // Note: We will not run tests on your code that would require it to pop
    // an element when the PQ is empty. Though you are welcome to if you are
    // familiar with them, you do not need to use exceptions in this project.
    // Runtime: O(log(n))
    virtual void pop() {
        swap(getElement(1), getElement(size()));
        data.pop_back();
        fixDown(1);
    } // pop()


    // Description: Return the most extreme (defined by 'compare') element of
    //              the PQ. This should be a reference for speed. It MUST
    //              be const because we cannot allow it to be modified, as
    //              that might make it no longer be the most extreme element.
    // Runtime: O(1)
    virtual const TYPE &top() const {
        // TODO: Implement this function.
        // std::cout <<"\tinside binary top() : data = ";
        // for (TYPE num : data) {
        //     std::cout << num << " ";
        // }
        // std::cout << std::endl;
        // std::cout <<"\tleaving binary top() : top = " << data.front()<< std::endl;
        return data.front();
        
    } // top()

    // void print() const {
    //     // TODO: Implement this function.
    //     std::cout <<"BinaryPQ print some result:";
    //     std::cout <<"\tdata = ";
    //     for (TYPE num : data) {
    //         std::cout << num << " ";
    //     }
    //     std::cout << std::endl;
    //     std::cout <<"\tleaving binary top() : top = " << data.front()<< std::endl;
    // } // top()

    // Description: Get the number of elements in the PQ.
    // Runtime: O(1)
    virtual std::size_t size() const {
        // std::cout <<"\nBinaryPQ info:";
        // std::cout <<"\tdata = ";
        // for (TYPE num : data) {
        //     std::cout << num << " ";
        // }
        // std::cout << std::endl;
        // std::cout <<"\t front = " << data.front()<< std::endl;
        // std::cout <<"\t back = " << data.back()<< std::endl;
        // std::cout <<"\t size = " << data.size()<< std::endl;
   
    //TODO: Implement this function.
        return data.size();
    } // size()


    // Description: Return true if the PQ is empty.
    // Runtime: O(1)
    virtual bool empty() const {
        if(data.size() == 0){
            return true;
        }
        return false;
    } // empty()


private:
    // Note: This vector *must* be used for your PQ implementation.
    std::vector<TYPE> data;
    // NOTE: You are not allowed to add any member variables. You don't need
    //       a "heapSize", since you can call your own size() member
    //       function, or check data.size().

    // TODO: Add any additional member functions you require here.
    //       For instance, you might add fixUp() and fixDown().

    void fixUp(size_t k){
        while(k > 1 && this->compare(getElement(k/2), getElement(k))){
            swap(getElement(k),getElement(k/2) );
            k /= 2;
        } // while
    } // fixUp()

    void fixDown(size_t k){
        while(2 * k <= size()){
            size_t j = 2 * k; // start with the left child
            if(j < size() && this->compare(getElement(j), getElement(j+1))){
                ++j;
            }
            if(this->compare(getElement(j), getElement(k))){
                break;
            }
            swap(getElement(k), getElement(j));
            k = j; // move down
        } // while
    } // fixDown()

    // Translate 1-based indexing into a 0-based vector

    TYPE &getElement(std::size_t i) { // just test to remove &
      return data[i - 1];
    }  // getElement()

    const TYPE &getElement(std::size_t i) const {
      return data[i - 1];
    }  // getElement()


}; // BinaryPQ


#endif // BINARYPQ_H
