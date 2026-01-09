#include <iostream>
#include "cpu.h"
#include "thread.h"
#include "mutex.h"
#include "cv.h"

using std::cout;
using std::endl;

int g = 0;

mutex mutex1;
cv cv1;

void child(uintptr_t arg){

    std::cout << "child thread " << g << " is running\n";
    g++;
    //cv1.signal();

}

void parent(uintptr_t arg)
{
    std::cout << "variables before\n";
    int i = 2;
    int j = 3;
    std::cout << "variables after\n";

    std::cout << "t1 before\n";
    thread t1(child, arg);
    std::cout << "t1 after\n";

    //mutex1.lock();

    while(true){
        std::cout << "while before\n";
        i = i + j;
        thread::yield();
        std::cout << "while after\n";
        if(g == 1){
            break;
        }
    }

    //mutex1.unlock();

    std::cout << "Got here\n";
}

int main()
{

    // enable interrupts here
    cpu::boot(1, parent, 0, false, true, 0);
}

/*
variables before
variables after
t1 before
t1 after
while before
child thread 0 is running
while after
Got here
All CPUs suspended.  Exiting.
*/