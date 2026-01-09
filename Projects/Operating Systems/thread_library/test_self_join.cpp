#include <iostream>
#include "cpu.h"
#include "thread.h"
#include "mutex.h"
#include "cv.h"

using std::cout;
using std::endl;

thread* t1_ptr;

// This is intended for a thread to try joining itself


void child1(uintptr_t arg)
{
    std::cout << "before child joins\n";
    t1_ptr->join();
    std::cout << "after child joins\n";
}

void parent(uintptr_t arg)
{
    std::cout << "before constructing child thread\n";
    t1_ptr = new thread(child1, arg);
    std::cout << "after constructing child thread\n";
    t1_ptr->join();
    std::cout << "after parent joins\n";
}

int main()
{
    cpu::boot(1, parent, 0, false, false, 0);
}
