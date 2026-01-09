#include <iostream>
#include <sys/resource.h>
#include "cpu.h"
#include "thread.h"
#include "mutex.h"
#include "cv.h"

using std::cout;
using std::endl;

int g = 0;
mutex mutex1;

void child2(uintptr_t arg){

    try{
        std::cout << "before unlocking\n";
        mutex1.unlock();
        std::cout << "after unlocking\n";
    }
    catch(const std::runtime_error& e){
        std::cout << "caught runtime error\n";
        g = 1;
    }

}

void child1(uintptr_t arg){

    mutex1.lock();
    while(true){
        thread::yield();
        if(g){
            break;
        }
    }
    mutex1.unlock();

}

void parent(uintptr_t arg)
{
    thread t1(child1, arg);
    thread t2(child2, arg);
}

int main()
{
    cpu::boot(16, parent, 0, false, false, 0);
}