/*
 * mutex.h -- interface to the mutex class
 *
 * You may add new variables and functions to this class.
 *
 * Do not modify any of the given function declarations.
 */

#pragma once
#include "mutex.h"
#include "cpu.h"
#include "thread.h"
#include <queue>
#include <memory>
#include "ucontext.h"

enum class Mutex_Status{
    Locked,
    Unlocked,
};

class mutex {
public:
    mutex();
    ~mutex();

    void lock();
    void unlock();

    /*
     * Disable the copy constructor and copy assignment operator.
     */
    mutex(const mutex&) = delete;
    mutex& operator=(const mutex&) = delete;

    /*
     * Move constructor and move assignment operator.  Implementing these is
     * optional in Project 2.
     */
    mutex(mutex&&);
    mutex& operator=(mutex&&);

    // The variables below were added

    // Only two options (locked or unlocked)
    Mutex_Status status;
    
    // This is a queue of threads (using TCB ptr) that are waiting on this lock
    std::queue<std::shared_ptr<TCB>> waiting_for_lock_queue;

    int mutex_owner_thread_id= -1;

    void mutex_lock_no_interrupts();
    void mutex_unlock_no_interrupts();

};