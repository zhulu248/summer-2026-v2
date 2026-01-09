#include <iostream>
#include "cpu.h"
#include "thread.h"
#include "mutex.h"
#include "cv.h"

using std::cout;
using std::endl;


mutex mutex1;
cv cv1;
int status = 0;

void child1(uintptr_t arg)
{

    mutex1.lock();

    cout << "child 1 has the lock." << endl;
    
    status++;

    mutex1.unlock();
    thread::yield();
    mutex1.lock();

    cv1.signal();
    
    cout << "child 1 has unlocked." << endl;

    mutex1.unlock();
}

void child2(uintptr_t arg)
{
    mutex1.lock();

    cout << "child 2 has the lock." << endl;

    while(status < 2){
        cv1.wait(mutex1);
        cout << "child 2 has been woken up." << endl;
    }

    cout << "child 2 has unlocked." << endl;
    mutex1.unlock();
}

void child3(uintptr_t arg){

    mutex1.lock();

    cout << "child 3 has the lock." << endl;
    
    while(status < 1){
        cv1.wait(mutex1);
    }

    status++; 

    cv1.signal();

    cout << "child 3 has unlocked." << endl;

    mutex1.unlock();

}

void parent(uintptr_t arg)
{
    thread t1 (child1, 0);
    thread t2 (child2, 0);
    thread t3 (child3, 0);

}

int main()
{
    cpu::boot(16, parent, 0, false, false, 0);
}


/*

child 1 has the lock.
child 2 has the lock.
child 3 has the lock.
child 3 has unlocked.
child 1 has unlocked.
child 2 has been woken up.
child 2 has unlocked.
All CPUs suspended.  Exiting.

*/