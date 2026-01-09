#include <iostream>
#include "cpu.h"
#include "thread.h"
#include "mutex.h"
#include "cv.h"

using std::cout;
using std::endl;

int g = 0;

void child(uintptr_t arg){

    std::cout << "child thread " << g << " is running\n";
    g++;

}

void parent(uintptr_t arg)
{
    int i = 2;
    int j = 3;

    
    thread t1(child, arg);
    thread t2(child, arg);
    thread::yield();

    
    std::cout << i + j << "\n";
    std::cout << "Got here 3\n";
}

int main()
{
    cpu::boot(1, parent, 0, false, false, 0);
}

/*

child thread 0 is running
child thread 1 is running
5
Got here 3
All CPUs suspended.  Exiting.

*/