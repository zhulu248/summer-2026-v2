#include <iostream>
#include "cpu.h"
#include "thread.h"
#include "mutex.h"
#include "cv.h"

using std::cout;
using std::endl;

mutex mutex1;
mutex mutex2;
mutex mutex3;
cv cv1;

int num_childs = 0;

void child(uintptr_t arg){

    mutex3.lock();
    num_childs++;
    if(num_childs > 1){
        cv1.broadcast();
    }
    std::cout << "before mutex 2 lock\n";
    while(true){
        cv1.wait(mutex3);
    }
    mutex3.unlock();
    
}

void main_thread(uintptr_t arg)
{
    mutex1.lock();
    std::cout << "in main thread\n";
    thread t1(child, arg);
    std::cout << "created child thread\n";
    while(true){
        thread t2(child, arg);
        cv1.wait(mutex1);
        if(num_childs > 1){
            break;
        }
    }
    std::cout << "back in main thread\n";
    mutex1.unlock();
}

int main(int argc, char **argv)
{
    cpu::boot(1, main_thread, 0, false, false, 0);
}