// Project identifier: 43DE0E0C4C76BFAA6D8C2F5AEAE0518A9C42CF4E
#include <deque>
#ifndef PAIRINGPQ_H
#define PAIRINGPQ_H


#include "Eecs281PQ.h"
#include <deque>
#include <utility>

// A specialized version of the priority queue ADT implemented as a pairing
// heap.
template<typename TYPE, typename COMP_FUNCTOR = std::less<TYPE>>
class PairingPQ : public Eecs281PQ<TYPE, COMP_FUNCTOR> {
    // This is a way to refer to the base class object.
    using BaseClass = Eecs281PQ<TYPE, COMP_FUNCTOR>;

public:
    // Each node within the pairing heap
    class Node {
        public:
            // TODO: After you add add one extra pointer (see below), be sure
            // to initialize it here.
            explicit Node(const TYPE &val)
                : elt{ val }, child{ nullptr }, sibling{ nullptr }, previous{ nullptr }
            {}

            // Description: Allows access to the element at that Node's
            // position.  There are two versions, getElt() and a dereference
            // operator, use whichever one seems more natural to you.
            // Runtime: O(1) - this has been provided for you.
            const TYPE &getElt() const { return elt; }
            const TYPE &operator*() const { return elt; }

            // The following line allows you to access any private data
            // members of this Node class from within the PairingPQ class.
            // (ie: myNode.elt is a legal statement in PairingPQ's add_node()
            // function).
            friend PairingPQ;

        private:
            TYPE elt;
            Node *child;
            Node *sibling;
            Node *previous;
            // TODO: Add one extra pointer (parent or previous) as desired.
    }; // Node


    // Description: Construct an empty pairing heap with an optional
    //              comparison functor.
    // Runtime: O(1)
    explicit PairingPQ(COMP_FUNCTOR comp = COMP_FUNCTOR()) :
        BaseClass{ comp }, root{ nullptr }, count{ 0 }{ 
        // TODO: Implement this function.
    } // PairingPQ()


    // Description: Construct a pairing heap out of an iterator range with an
    //              optional comparison functor.
    // Runtime: O(n) where n is number of elements in range.
    template<typename InputIterator>
    PairingPQ(InputIterator start, InputIterator end, COMP_FUNCTOR comp = COMP_FUNCTOR()) :
        BaseClass{ comp }, root{nullptr}, count{ 0 }{
        
        // starting at the start iterator, increment the start iterator until it is equal to end iterator
        // create a node using the content of the iterator
        
        while(start != end){
            addNode(*start);
            start++;  
        }
        

        
    } // PairingPQ()


    // Description: Copy constructor.
    // Runtime: O(n)
    PairingPQ(const PairingPQ &other) :
        BaseClass{ other.compare },root{nullptr},count{0} {
        
        //creates a deque of node* to store the nodes from the "other" PQ and shallow copies "count"
        std::deque<Node*> dq;
        // std::cout << "\t\tPairingPQ(const PairingPQ &other) 1" ;

        //count = other.count;
        //count = 0;
        // std::cout << "..2";
        //puts the root of "other" as the first element into the deque
        Node* ptr = nullptr;
        // std::cout << "..3"<< std::endl;
        if(other.root != nullptr){
            dq.push_back(other.root);
        }

        //adds in nearby nodes that aren't nullptr and adds new nodes to the paring PQ using the values from "other"
        while(!(dq.empty())){
            //std::cout << "\t\t\tinside while:" << std::endl;

            ptr = dq.front();
            dq.pop_front();
            // std::cout << "\t\t\tinside while: start elt = "<< ptr->elt << std::endl;

            if(ptr->sibling != nullptr){
                dq.push_back(ptr->sibling);
            }

            if(ptr->child != nullptr){
                dq.push_back(ptr->child);
            }

            // std::cout << "\t\t\tinside while: end elt = "<< ptr->elt << std::endl;
            push(ptr->elt);
        }
        // std::cout << "\t\t\toutside while: elt = "<< ptr->elt << std::endl;
    } // PairingPQ()


    // Description: Copy assignment operator.
    // Runtime: O(n)
    PairingPQ &operator=(const PairingPQ &rhs) {
        // TODO: Implement this function.
        // HINT: Use the copy-swap method from the "Arrays and Containers"
        // lecture.
        // std::cout << "\tPairingPQ &operator=(const PairingPQ &rhs) 1" << std::endl;
        PairingPQ temp {rhs};
        //PairingPQ temp {rhs};




        // std::cout << "\tPairingPQ &operator=(const PairingPQ &rhs) 2" << std::endl;
        std::swap(count, temp.count);
        // std::cout << "\tPairingPQ &operator=(const PairingPQ &rhs) 3" << std::endl;
        std::swap(root, temp.root); 
        // std::cout << "\tPairingPQ &operator=(const PairingPQ &rhs) 4" << std::endl;


        // error >>>>> root is pointer, rhs.root is a const point, not compatable

        return *this;

    } // operator=()


    // Description: Destructor
    // Runtime: O(n)
    ~PairingPQ() {

        //creates a deque of node* to store the nodes from the pairing PQ (Note: count handles itself)
        std::deque<Node*> dq;

        //puts the root as the first element into the deque
        Node* ptr = nullptr;
        if(root != nullptr){
            dq.push_back(root);
        }

        while(!(dq.empty())){
            ptr = dq.front();
            dq.pop_front();

            if(ptr->sibling != nullptr){
                dq.push_back(ptr->sibling);
            }

            if(ptr->child != nullptr){
                dq.push_back(ptr->child);
            }

            delete ptr;
        }
    } // ~PairingPQ()


    // Description: Assumes that all elements inside the pairing heap are out
    //              of order and 'rebuilds' the pairing heap by fixing the
    //              pairing heap invariant.  You CANNOT delete 'old' nodes
    //              and create new ones!
    // Runtime: O(n)
    virtual void updatePriorities() {

        std::deque<Node*> dq;
        Node* big_ptr = nullptr;

        if(root != nullptr){
            if(root->child != nullptr){
                dq.push_back(root->child);
                root->child = nullptr;
            }
        }
        
        while(!(dq.empty())){
            big_ptr = dq.front();
            dq.pop_front();

            if(big_ptr->child != nullptr){
                dq.push_back(big_ptr->child);
            }

            if(big_ptr->sibling != nullptr){
                dq.push_back(big_ptr->sibling);
            }

            big_ptr->previous = nullptr;
            big_ptr->sibling = nullptr;
            big_ptr->child = nullptr;

            root = meld(root, big_ptr);
        }

    } // updatePriorities()


    // Description: Add a new element to the pairing heap. This is already
    //              done. You should implement push functionality entirely
    //              in the addNode() function, and this function calls
    //              addNode().
    // Runtime: O(1)
    virtual void push(const TYPE &val) {
        addNode(val);
    } // push()


    // Description: Remove the most extreme (defined by 'compare') element
    //              from the pairing heap.
    // Note: We will not run tests on your code that would require it to pop
    // an element when the pairing heap is empty. Though you are welcome to
    // if you are familiar with them, you do not need to use exceptions in
    // this project.
    // Runtime: Amortized O(log(n))
    virtual void pop() {

        Node* big_ptr = root->child;
        count--;
        delete root;
        root = nullptr;

        // Keeps adding all of the removed root's children to a deque. 
        std::deque<Node*> dq;
        while(big_ptr != nullptr){
            Node* sibling_ptr = big_ptr->sibling;
            big_ptr->previous = nullptr;
            big_ptr->sibling = nullptr;
            dq.push_back(big_ptr);
            big_ptr = sibling_ptr;
        }

        // Melds using multi-pass
        while(dq.size() > 1){
            Node* tree_a = dq.front();
            dq.pop_front();
            Node* tree_b = dq.front();
            dq.pop_front();
            Node* tree_ab = meld(tree_a, tree_b);
            dq.push_back(tree_ab);
        }

        // If the dq is not empty set the new root to the remaining Node*
        if(dq.size() == 1){
            root = dq.front();
        } 

    } // pop()


    // Description: Return the most extreme (defined by 'compare') element of
    //              the pairing heap. This should be a reference for speed.
    //              It MUST be const because we cannot allow it to be
    //              modified, as that might make it no longer be the most
    //              extreme element.
    // Runtime: O(1)
    virtual const TYPE &top() const {
        // TODO: Implement this function
        return root->elt;
    } // top()


    // Description: Get the number of elements in the pairing heap.
    // Runtime: O(1)
    virtual std::size_t size() const {
        return count;
    } // size()

    // Description: Return true if the pairing heap is empty.
    // Runtime: O(1)
    virtual bool empty() const {
        return count == 0;
    } // empty()


    // Description: Updates the priority of an element already in the pairing
    //              heap by replacing the element refered to by the Node with
    //              new_value.  Must maintain pairing heap invariants.
    //
    // PRECONDITION: The new priority, given by 'new_value' must be more
    //              extreme (as defined by comp) than the old priority.
    //
    // Runtime: As discussed in reading material.
    void updateElt(Node* node, const TYPE &new_value) {
        // TODO: Implement this function
        node->elt = new_value;

        // 3 Cases (remember to disconnect the previous and sibling ptr)
        // 1) The node being updated is the leftmost node on its row
        // 2) The node being updated is the rightmost node on its row
        // 3) The node being updated is in the middle of its row

        if(root != node){ // if the root == node, don't change anything

            if(node->previous->child == node){ // the node is the leftmost
                if(node->sibling != nullptr){
                    node->sibling->previous = node->previous;
                }
                node->previous->child = node->sibling;
                node->sibling = nullptr;
                node->previous = nullptr;                
                root = meld(root, node);
            } else if(node->sibling == nullptr){ // the node is rightmost
                node->previous->sibling = nullptr;
                node->previous = nullptr;               
                root = meld(root, node);
            } else {                             // the node is somewhere between two siblings
                node->sibling->previous = node->previous;
                node->previous->sibling = node->sibling;
                node->sibling = nullptr;
                node->previous = nullptr;
                root = meld(root, node);
            }
        }

    } // updateElt()


    // Description: Add a new element to the pairing heap. Returns a Node*
    //              corresponding to the newly added element.
    // Runtime: O(1)
    // NOTE: Whenever you create a node, and thus return a Node *, you must
    //       be sure to never move or copy/delete that node in the future,
    //       until it is eliminated by the user calling pop(). Remember this
    //       when you implement updateElt() and updatePriorities().
    Node* addNode(const TYPE &val) {
        // TODO: Implement this function
        Node* in_Node = new Node(val);
        count++;

        if(root == nullptr){ // in case the pairing PQ is empty
            root = in_Node;
            return root;
        } else {
            root = meld(root, in_Node);
            return in_Node;
        }

    } // addNode()


private:
    // TODO: Add any additional member variables or member functions you
    // require here.
    Node* root;
    size_t count;
    // TODO: We recommend creating a 'meld' function (see the Pairing Heap
    // papers).
    Node* meld(Node* tree_a, Node* tree_b){

        Node* ptr = nullptr;

        if(this->compare(tree_a->elt, tree_b->elt)){ // true if tree_b has higher priority
            ptr = tree_b->child;
            tree_b->child = tree_a;
            tree_a->previous = tree_b;
            tree_a->sibling = ptr;
            return tree_b;
        } else { // true if tree_a has higher priority
            ptr = tree_a->child;
            tree_a->child = tree_b;
            tree_b->previous = tree_a;
            tree_b->sibling = ptr;
            return tree_a;
        }

    }
    // NOTE: For member variables, you are only allowed to add a "root
    //       pointer" and a "count" of the number of nodes. Anything else
    //       (such as a deque) should be declared inside of member functions
    //       as needed.
};


#endif // PAIRINGPQ_H
