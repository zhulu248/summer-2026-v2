#include <iostream>
#include "cpu.h"
#include "thread.h"
#include "mutex.h"
#include "cv.h"

using std::cout;
using std::endl;

int g = 0;

void child(uintptr_t arg){

    std::cout << "child thread is running\n";

}

void parent(uintptr_t arg)
{
    int i = 2;
    int j = 3;

    
    thread t1(child, arg);
    thread::yield();

    
    std::cout << i + j << "\n";
    std::cout << "Got here 3\n";
}

int main()
{
    cpu::boot(1, parent, 0, false, false, 0);
}


/*

child thread is running
5
Got here 3
All CPUs suspended.  Exiting.

*/