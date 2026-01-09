#include <iostream>
#include "cpu.h"
#include "thread.h"
#include "mutex.h"
#include "cv.h"

using std::cout;
using std::endl;

mutex mutex1;
mutex mutex2;
cv cv1;

void child(uintptr_t arg){

    std::cout << "in child thread\n";
    std::cout << "in child thread\n";
    
}

void main_thread(uintptr_t arg)
{
    mutex1.lock();
    std::cout << "in main thread\n";
    thread t1(child, arg);
    std::cout << "created child thread\n";
    while(true){
        cv1.wait(mutex2);
    }
    std::cout << "back in main thread\n";
    mutex1.unlock();
}

int main(int argc, char **argv)
{
    cpu::boot(1, main_thread, 0, false, false, 0);
}