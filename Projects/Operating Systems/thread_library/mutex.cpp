// Code for mutex class

#include "mutex.h"
#include "cpu.h"
#include "thread.h"
#include <queue>
#include <memory>
#include <atomic>
#include <iostream>
#include "ucontext.h"
#include <stdexcept>


// Constructor sets the mutex to unlocked at the start.
mutex::mutex(){

    assert_interrupts_enabled();
    protections protection;
    assert_interrupts_disabled();

    status = Mutex_Status::Unlocked;
}

// Destructor doesn't do anything.
mutex::~mutex(){
    assert_interrupts_enabled();
}


void mutex::mutex_lock_no_interrupts(){

    assert_interrupts_disabled();

    // If the mutex is held by another thread, put the currently running thread on a queue of threads waiting to get the lock.
    // If the mutex is not held accquire it and set the owner id to the id of the currently running thread.
    if (status == Mutex_Status::Locked) {
        waiting_for_lock_queue.push(cpu::self()->running_thread);

        // If there is a runnable thread swap to it, otherwise cpu goes to sleep.
        assert_interrupts_disabled();
        cpu_swap();
        assert_interrupts_disabled();

    } else {

        status = Mutex_Status::Locked;
        mutex_owner_thread_id = cpu::self()->running_thread->thread_ID;

    }

}

void mutex::lock(){

    assert_interrupts_enabled();
    protections protection;
    assert_interrupts_disabled();

    // Lock the mutex assuming no interrupts will occur.
    mutex_lock_no_interrupts();

}

void mutex::mutex_unlock_no_interrupts(){

    assert_interrupts_disabled();

    // something going on here:
    // This is error handling for when a thread tries to unlock a mutex it does not hold.
    if (mutex_owner_thread_id != cpu::self()->running_thread->thread_ID) {
        throw std::runtime_error("Mutex without lock trying to unlock.");
    }

    // This represents the thread giving up the lock.
    status = Mutex_Status::Unlocked;
        
    // If there is a thread waiting for the lock, we hand the lock of to the first thread that is waiting to accquire it.
    if (!waiting_for_lock_queue.empty()) {
        ready_queue.push(waiting_for_lock_queue.front());
        mutex_owner_thread_id = waiting_for_lock_queue.front()->thread_ID;
        waiting_for_lock_queue.pop();
        status = Mutex_Status::Locked;
        
        //Wake up a cpu.
        wake_cpu();
    }    
}

void mutex::unlock(){

    assert_interrupts_enabled();
    protections protection;
    assert_interrupts_disabled();
    
    // Unlock the mutex assuming no interrupts will occur.
    mutex_unlock_no_interrupts();
}