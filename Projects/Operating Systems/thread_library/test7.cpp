#include <iostream>
#include <memory>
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
    int i = 0;
    
    thread t1(child, arg);
    i++;
    thread t2(child, arg);
    i++;
    
    t1.join();

    thread t3(child, arg);
    i++;

    std::cout << "Got here: " << i << "\n";

    t3.join();
    
    thread t4(child, arg);
    i++;

    std::cout << "Got here: " << i << "\n";

    t4.join();

    std::cout << "Got here: " << i << "\n";
}

int main()
{
    cpu::boot(1, parent, 0, false, false, 0);
}

/*

child thread 0 is running
child thread 1 is running
Got here: 3
child thread 2 is running
Got here: 4
child thread 3 is running
Got here: 4
All CPUs suspended.  Exiting.

*/