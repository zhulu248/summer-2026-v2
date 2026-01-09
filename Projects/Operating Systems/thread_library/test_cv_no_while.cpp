#include <iostream>
#include <memory>
#include "cpu.h"
#include "thread.h"
#include "mutex.h"
#include "cv.h"

using std::cout;
using std::endl;

int g = 0;
mutex m1;
cv cv1;
int num = 0;


// Calling cv::wait without checking a condition in a while loop

void child1(uintptr_t arg){
    m1.lock();
    std::cout << "child 1 thread " << g << " is running\n";
    
    if(num<2){
        cv1.wait(m1);
        
    }

    m1.unlock();
}

void child2(uintptr_t arg){
    m1.lock();
    std::cout << "child 2 thread " << g << " is running\n";
    cv1.signal();
    ++num;
    m1.unlock();

}

void parent(uintptr_t arg)
{

    
    thread t1(child1, arg);

    thread t2(child2, arg);
    

    
}

int main()
{
    cpu::boot(1, parent, 0, false, false, 0);
}