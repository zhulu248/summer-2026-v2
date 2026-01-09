// testing join queue

#include <iostream>
#include <memory>
#include "cpu.h"
#include "thread.h"
#include "mutex.h"
#include "cv.h"

using std::cout;
using std::endl;

thread* t5_ptr;

int g = 0;

void child2(uintptr_t arg){

    std::cout << "child2 thread is running\n";

}

void child(uintptr_t arg){

    //std::cout << "child thread " << g << " is running\n";
    if(arg == 1){
        t5_ptr = new thread(child2, arg);
        t5_ptr->join();
    }
    else if(arg == 2){
        t5_ptr->join();
    }
    std::cout << "child thread " << g << " is running\n";
    g++;

}

void parent(uintptr_t arg)
{
    int i = 0;
    
    thread t1(child, 0);
    thread t2(child, 0);
    thread t3(child, 1);
    thread t4(child, 2);

    thread::yield();

    std::cout << "Got here: " << i << "\n";
    

}

int main()
{
    cpu::boot(1, parent, 0, false, false, 0);
}


/*

child thread 0 is running
child thread 1 is running
Got here: 0
child2 thread is running
child thread 2 is running
child thread 3 is running
All CPUs suspended.  Exiting.

*/