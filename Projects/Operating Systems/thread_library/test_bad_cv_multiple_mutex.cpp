#include <iostream>
#include "cpu.h"
#include "thread.h"
#include "mutex.h"
#include "cv.h"

using std::cout;
using std::endl;

// This is intended to use the same cv with multiple mutexes

mutex mutex1;
mutex mutex2;
cv cv1;
int m1_status = 0;
int m2_status = 0;

void child1(uintptr_t arg)
{

    mutex1.lock();
    cout << "child 1 has the lock 1." << endl;

    while(m1_status == 0){
        cv1.wait(mutex1);
    }

    mutex1.unlock();
    mutex2.lock();
    cout << "child 1 has the lock 2." << endl;

    while(m2_status == 1){
        cv1.wait(mutex2);
    }

    m2_status = 1;
    cv1.signal();

    mutex2.unlock();
}

void child2(uintptr_t arg)
{
    mutex1.lock();

    cout << "child 2 has the lock 1." << endl;

    m1_status = 1;
    cv1.signal();

    mutex2.lock();
    mutex1.unlock();

    while(m2_status == 0){
        cv1.wait(mutex1);
    }

    cout << "child 2 has lock 2." << endl;
    mutex2.unlock();
}


void parent(uintptr_t arg)
{
    thread t1 (child1, 0);
    thread t2 (child2, 0);

}

int main()
{
    cpu::boot(1, parent, 0, false, false, 0);
}
