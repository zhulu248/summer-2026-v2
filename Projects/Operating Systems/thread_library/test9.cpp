#include <iostream>
#include "cpu.h"
#include "thread.h"
#include "mutex.h"
#include "cv.h"

using std::cout;
using std::endl;


mutex mutex1;
cv cv1;
int status = 1;

void child1(uintptr_t arg)
{

    mutex1.lock();


    cout << "child 1 has the lock." << endl;
    while(status == 1){
        cv1.wait(mutex1);
    }
    
    cout << "status is now 0. I am child 1." << endl;
    mutex1.unlock();
}

void child2(uintptr_t arg)
{
    mutex1.lock();

    cout << "child 2 has the lock." << endl;
    while(status == 1){
        cv1.wait(mutex1);
    }

    cout << "status is now 0. I am child 2." << endl;
    mutex1.unlock();
}

void child3(uintptr_t arg){

    mutex1.lock();

    cout << "child 3 has the lock." << endl;
    
    status = 0;

    cv1.broadcast();

    cout << "status is now 0. I am child 3." << endl;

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
status is now 0. I am child 3.
status is now 0. I am child 1.
status is now 0. I am child 2.
All CPUs suspended.  Exiting.

*/