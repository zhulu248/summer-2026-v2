#include <iostream>
#include "cpu.h"
#include "thread.h"
#include "mutex.h"

using std::cout;
using std::endl;


mutex mutex1;
mutex mutex2;

void loop1(uintptr_t arg)
{

    mutex1.lock();
    cout << "loop1 got mutex1" << endl;
    mutex2.lock();
    cout << "loop1 got mutex2" << endl;
    thread::yield();
    cout << "loop1 is running again" << endl;
    mutex2.unlock();
    cout << "loop1 released mutex2" << endl;
    mutex1.unlock();
    cout << "loop1 released mutex1" << endl;
}

void loop2(uintptr_t arg)
{
    mutex1.lock();
    cout << "loop2 got mutex1" << endl;
    mutex2.lock();
    cout << "loop2 got mutex2" << endl;
    mutex1.unlock();
    cout << "loop2 released mutex1" << endl;
    mutex2.unlock();
    cout << "loop2 released mutex2" << endl;
}

void parent(uintptr_t arg)
{
    thread t1 (loop1, reinterpret_cast<uintptr_t>("child thread 1"));
    thread t2 (loop2, reinterpret_cast<uintptr_t>("child thread 2"));
    // loop(reinterpret_cast<uintptr_t>("parent thread"));
}

int main()
{
    cpu::boot(16, parent, 0, false, false, 0);
}


/*

loop1 got mutex1
loop1 got mutex2
loop1 is running again
loop1 released mutex2
loop2 released mutex1
loop2 got mutex1
loop2 got mutex2
loop2 released mutex1
loop2 released mutex2
All CPUs suspended.  Exiting.

*/