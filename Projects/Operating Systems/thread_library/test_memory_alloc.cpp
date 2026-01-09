#include <iostream>
#include <sys/resource.h>
#include "cpu.h"
#include "thread.h"
#include "mutex.h"
#include "cv.h"

using std::cout;
using std::endl;

int g = 0;

void child(uintptr_t arg){

    std::cout << "child thread\n";

}

void parent(uintptr_t arg)
{
    struct rlimit new_limit;
    new_limit.rlim_cur = 1024;
    new_limit.rlim_max = 1024;
    setrlimit(RLIMIT_AS, &new_limit);

    while(true){
        std::cout << "making thread\n";
        try{
            thread t(child, arg);
        }
        catch(const std::bad_alloc& e){
            break;
        }
    }

    std::cout << "end\n";

}

int main()
{
    cpu::boot(1, parent, 0, false, false, 0);
}
