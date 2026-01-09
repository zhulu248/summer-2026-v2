#include <iostream>
#include "cpu.h"
#include "thread.h"
#include "mutex.h"
#include "cv.h"

using std::cout;
using std::endl;

mutex mutex1;
cv cv1;

void child(uintptr_t arg){

    mutex1.lock();
    std::cout << "lock acquired\n";

}

void main_thread(uintptr_t arg)
{
    
    thread t1(child, arg);

    mutex1.lock();
    while(true){
        cv1.wait(mutex1);
    }

}

int main(int argc, char **argv)
{
    cpu::boot(1, main_thread, 0, false, false, 0);
}


/*

lock acquired
All CPUs suspended.  Exiting.

*/