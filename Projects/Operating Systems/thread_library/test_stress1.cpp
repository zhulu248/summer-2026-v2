#include <iostream>
#include "cpu.h"
#include "thread.h"
#include "mutex.h"
#include "cv.h"

using std::cout;
using std::endl;

// Trying to do everything

mutex mutex1;
mutex mutex2;

cv cv1;
cv cv2;

thread *t_ptr;
thread *t_ptr2;

int t = 0;
int i = 0;
int j = 0;

int other_num = 0;
int child_num = 0;
int another_num = 0;

void other(uintptr_t arg){

    std::cout << "other " << arg << " begins\n";
    t_ptr->join();
    std::cout << "after t_ptr joins\n";
    t_ptr2->join();
    std::cout << "after t_ptr2 joins\n";
    std::cout << "before other waits\n";
    cv1.wait(mutex1);
    std::cout << "after other waits\n";
    t_ptr->join();
    std::cout << "after t_ptr joins\n";
    t_ptr2->join();
    std::cout << "after t_ptr2 joins\n";
    std::cout << "other " << arg << " ends\n";

}

void child(uintptr_t arg)
{

    std::cout << "child " << arg << " begins\n";

   try{
        mutex1.unlock();
   }
   catch(const std::runtime_error& e){

        std::cout << "runtime error caught for mutex 2 unlock\n";

   }
   try{
        mutex2.unlock();
   }
   catch(const std::runtime_error& e){

        std::cout << "runtime error caught for mutex 2 unlock\n";

   }

   if(t <= 20){
        std::cout << "before t_ptr joins\n";
        t_ptr->join();
        std::cout << "after t_ptr joins\n";
   }

   if(t == 22){
        std::cout << "before t_ptr2 joins\n";
        t_ptr2->join();
        std::cout << "after t_ptr2 joins\n";
   }

   std::cout << "child " << arg << " ends\n";
  
}

void another(uintptr_t arg){

    std::cout << "before another " << arg << " sleeps\n";
    cv2.wait(mutex2);
    std::cout << "after another " << arg << " sleeps\n";

}


void parent(uintptr_t arg)
{
    mutex1.lock();
    std::cout << "before while\n";

    while(true){
        try{
            if(t == 20){
                std::cout << "before ptr to other thread set\n";
                t_ptr = new thread(other, other_num);
                other_num++;
                std::cout << "after ptr to other thread set\n";
            }
            else if(t == 21){
                std::cout << "before ptr to child thread set\n";
                t_ptr2 = new thread(child, child_num);
                child_num++;
                std::cout << "after ptr to child thread set\n";
            }
            else{
                std::cout << "before child thread made\n";
                thread t1(child, child_num);
                child_num++;
                std::cout << "after child thread made\n";
            }
        }
        catch(const std::bad_alloc& e){
            std::cout << "bad alloc caught\n";
        }
        t++;
    }

    mutex2.lock();
    std::cout << "mutex2 locked\n";
    thread::yield();

    if(true){
        cv1.wait(mutex1);
        std::cout << "mutex1 cv wait\n";
        cv1.wait(mutex2);
        std::cout << "mutex2 cv wait\n";
    }

    while(true){
        thread t(another, i);
        std::cout << "after another thread " << i << " created\n";
        another_num;
        i++;
        if(i >= 5){
            cv2.broadcast();
            std::cout << "cv2 broadcast\n";
            break;
        }
    }

    thread::yield();

    while(true){
        thread t(another, j);
        std::cout << "after another thread " << j << " created\n";
        another_num++;
        j++;
        if(j >= 5){
            break;
        }
    }

    std::cout << "before " << j << " signaled\n";
    cv2.signal();
    std::cout << "after " << j << " signaled\n";

    std::cout << "before mutex 1 unlocked\n";
    mutex1.unlock();
    std::cout << "after mutex 1 unlocked\n";
    thread t(another, another_num);
    std::cout << "after another thread " << another_num << " created\n";
    another_num++;
    std::cout << "before mutex 2 unlocked\n";
    mutex2.unlock();
    std::cout << "after mutex 2 unlocked\n";
    thread t(child, child_num);
    std::cout << "after child thread " << child_num << " created\n";
    child_num++;

    mutex1.lock();
    mutex2.lock();
    std::cout << "mutex 1 and 2 now locked\n";

    std::cout << "t_ptr before update\n";
    t_ptr = new thread(other, arg);
    std::cout << "t_ptr after update\n";

    thread::yield();

    std::cout << "before broadcast 1 & 2\n";

    cv1.broadcast();
    cv2.broadcast();

    std::cout << "before broadcast 1 & 2\n";


}

int main()
{
    cpu::boot(1, parent, 0, false, false, 0);
}
