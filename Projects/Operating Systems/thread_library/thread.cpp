// Code for thread library and thread class
#include <queue>
#include <memory>
#include <cassert>
#include <stdexcept>
#include <iostream>
#include "ucontext.h"
#include "thread.h"
#include "cpu.h"

#include <atomic>
#include <iostream>

// The thread object should initialize a TCB and put it on the ready queue
thread::thread(thread_startfunc_t func, uintptr_t arg){

    assert_interrupts_enabled();
    protections protection;
    assert_interrupts_disabled();

    my_TCB_ptr = std::make_shared<TCB>();


    // Updating the thread ID
    my_TCB_ptr->thread_ID = thread_count;
    thread_count++; 
    my_TCB_ptr->func = func;
    my_TCB_ptr->arg = arg;
    my_TCB_ptr->is_alive = true;

    // Creating the ucontext_t for the thread 
    makecontext(my_TCB_ptr->ucp.get(), my_TCB_ptr->stack_base_ptr.get(), STACK_SIZE, initialize_thread, 0); 

    // Push the thread into the ready queue
    ready_queue.push(my_TCB_ptr);

    // Wake up a sleeping cpu
    assert_interrupts_disabled();
    wake_cpu();
}

// This does nothing since the stream of execution needs the TCB 
// and the stream of execution is independent from the thread object lifetime
thread::~thread(){
    cpu::interrupt_disable();
    cpu::interrupt_enable();
}

// If the thread that join was called on is not finished put the running thread on the queue
// of threads waiting for that particular thread to join
// Free the cpu to run the first ready thread.
void thread::join(){

    assert_interrupts_enabled();
    protections protection;
    assert_interrupts_disabled();

    if(my_TCB_ptr->is_alive){

        // block until the thread's status is done
        my_TCB_ptr->waiting_on_completion.push(cpu::self()->running_thread);
        
        // If there is a runnable thread swap to it, otherwise cpu goes to sleep.
        assert_interrupts_disabled();
        cpu_swap();
        assert_interrupts_disabled();
    }

}

// Push the currently running thread onto the ready queue and swap to the first ready thread.
void thread::yield(){

    assert_interrupts_enabled();
    protections protection;
    assert_interrupts_disabled();

    ready_queue.push(cpu::self()->running_thread);

    assert_interrupts_disabled();
    cpu_swap();
    assert_interrupts_disabled();
}