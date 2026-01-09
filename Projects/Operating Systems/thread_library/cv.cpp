// Code for cv class

#include "mutex.h"
#include "cpu.h"
#include "cv.h"
#include "thread.h"
#include <queue>
#include <memory>
#include <atomic>
#include "ucontext.h"
#include <cassert>

// This does nothing.
cv::cv(){
    cpu::interrupt_disable();
    cpu::interrupt_enable();
}

// This does nothing.
cv::~cv(){
    assert_interrupts_enabled();
    cpu::interrupt_disable();
    assert(waiting_for_cv_queue.size() == 0);
    cpu::interrupt_enable();
}

void cv::wait(mutex& mutex){

    assert_interrupts_enabled();
    protections protection;
    assert_interrupts_disabled();

    // Unlock the mutex assuming no interrupts will occur.
    // Did not use mutex_unlock because mutex_unlock is called with interrupts enabled.
    mutex.mutex_unlock_no_interrupts();

    // Put the running thread on the queue of threads waiting for cv.
    waiting_for_cv_queue.push(cpu::self()->running_thread);

    // If there is a runnable thread swap to it, otherwise cpu goes to sleep.
    assert_interrupts_disabled();
    cpu_swap();
    assert_interrupts_disabled();

    // Reaccquire the mutex assuming that interrupts are disabled.
    mutex.mutex_lock_no_interrupts();
}



void cv::signal(){

    assert_interrupts_enabled();
    protections protection;
    assert_interrupts_disabled();

    // Wake up the first thread waiting for the cv.
    if (!waiting_for_cv_queue.empty()) {

        // Put the thread on the ready queue.
        ready_queue.push(waiting_for_cv_queue.front());

        // Remove it from the queue of threads waiting on the cv.
        waiting_for_cv_queue.pop();

        // Wake up a sleeping cpu
        wake_cpu();
    }
}



void cv::broadcast(){

    assert_interrupts_enabled();
    protections protection;
    assert_interrupts_disabled();

    // Keep looping until all of the threads on the cv queue have been pushed to the ready queue.
    while (!waiting_for_cv_queue.empty()) {
        ready_queue.push(waiting_for_cv_queue.front());
        waiting_for_cv_queue.pop();

        // Wake up a sleeping cpu for each thread that is pushed to ready queue.
        wake_cpu();
    }
}