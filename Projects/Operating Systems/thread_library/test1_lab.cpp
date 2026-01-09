#include <iostream>
#include "cpu.h"
#include "thread.h"
#include "mutex.h"
#include "cv.h"

using std::cout;
using std::endl;

void child(uintptr_t arg){

    std::cout << "in child thread\n";
    std::cout << "in child thread\n";
    
}

void main_thread(uintptr_t arg)
{
    std::cout << "in main thread\n";
    thread t1(child, arg);
    std::cout << "created child thread\n";
    thread::yield();
    std::cout << "back in main thread\n";
}

int main(int argc, char **argv)
{
    cpu::boot(1, main_thread, 0, false, false, 0);
}

/*

in main thread
created child thread
in child thread
in child thread
back in main thread
All CPUs suspended.  Exiting.

*/