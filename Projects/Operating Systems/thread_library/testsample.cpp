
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

void loop(uintptr_t arg)
{
    auto id = reinterpret_cast<char*>(arg);

    mutex1.lock();
    cout << "loop called by " << id << endl;

    int i;
    for (i=0; i<5; i++, g++) {
        cout << id << ":	" << i << "	" << g << endl;
        mutex1.unlock();
        thread::yield();
        mutex1.lock();
    }
    cout << id << ":	" << i << "	" << g << endl;
    mutex1.unlock();
}

void parent(uintptr_t arg)
{
    thread t1 (loop, reinterpret_cast<uintptr_t>("child thread"));
    loop(reinterpret_cast<uintptr_t>("parent thread"));
}

int main()
{
    cpu::boot(1, parent, 0, false, false, 0);
}


/*

loop called by parent thread
parent thread:  0       0
loop called by child thread
child thread:   0       0
parent thread:  1       1
child thread:   1       2
parent thread:  2       3
child thread:   2       4
parent thread:  3       5
child thread:   3       6
parent thread:  4       7
child thread:   4       8
parent thread:  5       9
child thread:   5       10
All CPUs suspended.  Exiting.

*/