// Code for cpu class

#include "cpu.h"
#include "thread.h"
#include <queue>
#include <memory>
#include <iostream>
#include <cassert>
#include <atomic>

// Global ready queue shared by all cpu(s) 
std::queue<std::shared_ptr<TCB>> ready_queue;

// Global sleeping cpu queue shared by all cpu(s) 
std::queue<cpu*> sleeping_cpus;

// Global thread counter used to create distinct threads 
int thread_count = 0;

// Global cpu counter used to create distinct cpus
int cpu_count = 0;

// Disables interrupts and get guard when a protection object is created.
protections::protections(){
  assert_interrupts_enabled();
  cpu::interrupt_disable();
  while (cpu::guard.exchange(true, std::memory_order_acquire)) {}
}

// Enable interrupts and release guard when a protection object is destroyed.
protections::~protections(){
  assert_interrupts_disabled();
  cpu::guard.store(false, std::memory_order_release);
  cpu::interrupt_enable();
}

// This function is used to call interrupt_enable_suspend. 
// A cpu should swapcontext to this when it wants to sleep.
void cpu_sleep(){

  assert_interrupts_disabled();

  // If there are no threads to run, restart at beginning of while loop
  while(true){
    try {
      // Push the cpu to sleeping cpus
      assert_interrupts_disabled();
      // Pushing to sleeping_cpu may cause bad alloc
      sleeping_cpus.push(cpu::self()->my_cpu_ptr);

    } catch (const std::bad_alloc& e) {
      // If bad alloc thrown, release guard and then enable interrupts
      assert_interrupts_disabled();
      cpu::guard.store(false, std::memory_order_release);
      cpu::interrupt_enable();
      throw;
    }

    // Release the guard if the cpu suspends
    assert_interrupts_disabled();
    cpu::guard.store(false, std::memory_order_release);
    cpu::interrupt_enable_suspend();

    // The cpu wakes up without guard and interrupts enabled, so re-get guard and disable interrupts
    assert_interrupts_enabled();
    cpu::interrupt_disable();
    while((cpu::guard.exchange(true, std::memory_order_acquire))) {}

    // Start running a thread off the ready queue if there is a thread to run
    if(!ready_queue.empty()){
      cpu::self()->running_thread = ready_queue.front();
      ready_queue.pop();
      assert_interrupts_disabled();
      swapcontext(cpu::self()->cpu_sleep_ptr.get(), cpu::self()->running_thread->ucp.get());
      assert_interrupts_disabled();
    }
  }
}

// Always calls this with interrupts disabled and guard on.
// Create a copy of the my_cpu_ptr at the front of the sleeping cpu.
// Pop it off the queue.
// Send an ipi interrupt to that cpu.
void wake_cpu(){
  assert_interrupts_disabled();
  if(!sleeping_cpus.empty()){
    cpu *cpu_ptr = sleeping_cpus.front();
    sleeping_cpus.pop();
    cpu_ptr->interrupt_send();
  }
}

// Always call with guard on and interrupts disabled.
// Swaps to the next ready thread.
// cpu::self()->old prevents the information of the previous thread from going out of scope.
void swap_next(){
  assert_interrupts_disabled();
  cpu::self()->old = cpu::self()->running_thread;
  cpu::self()->running_thread = ready_queue.front();
  ready_queue.pop();
  assert_interrupts_disabled();
  swapcontext(cpu::self()->old->ucp.get(), cpu::self()->running_thread->ucp.get());
  assert_interrupts_disabled();
}

// Always call with guard on and interrupts disabled.
// Sets context for the next ready thread.
// cpu::self()->old prevents the information of the previous thread from going out of scope.
void set_next(){
  assert_interrupts_disabled();
  cpu::self()->old = cpu::self()->running_thread;
  cpu::self()->running_thread = ready_queue.front();
  ready_queue.pop();
  setcontext(cpu::self()->running_thread->ucp.get());
}

// If the cpu has a thread to run, set its context.
// Otherwise call interrupt enable suspend and put cpu in sleeping queue.
// Always call this with interrupts disabled and guard on
void cpu_set(){
  assert_interrupts_disabled();
  if(!ready_queue.empty()){
    set_next();
  } else {
    swapcontext(cpu::self()->running_thread->ucp.get(), cpu::self()->cpu_sleep_ptr.get());
  }
  assert_interrupts_disabled();
}

// If the cpu has a thread to run, swap to its context.
// Otherwise call interrupt enable suspend and put cpu in sleeping queue.
// Always call this with interrupts disabled and guard on
void cpu_swap(){
  assert_interrupts_disabled();
  if(!ready_queue.empty()){
    swap_next();
  } else {
    swapcontext(cpu::self()->running_thread->ucp.get(), cpu::self()->cpu_sleep_ptr.get());
  }
  assert_interrupts_disabled();
}

// Disable interrupts at beginning, enable when function goes out of scope.
// The CPU needs to reacquire the guard before using the ready queue and wake up a cpu.
// Puts the interrupted thread on the ready queue and runs the first ready thread.
void handle_timed_interrupts(){
  assert_interrupts_enabled();
  protections protection;
  assert_interrupts_disabled();
  ready_queue.push(cpu::self()->running_thread);
  wake_cpu();
  swap_next();
  assert_interrupts_disabled();
}

// Disable interrupts at beginning, enable when function goes out of scope.
// The CPU needs to reacquire the guard before calling cpu_set().
// Set a thread on the cpu if possible.
void handle_ipi_interrupts(){}

void initialize_thread(){

  // Assume interrupts are disable because thread is parent or was swapped to
  assert_interrupts_disabled();

  // The CPU should not have the guard while running the user code
  cpu::guard.store(false, std::memory_order_release);

  // Enable interrupts before running user code.
  cpu::interrupt_enable();

  assert_interrupts_enabled();

  // Run user code.
  cpu::self()->running_thread->func(cpu::self()->running_thread->arg);

  assert_interrupts_enabled();

  // Re-get protection
  protections protection;

  assert_interrupts_disabled();

  // This thread's stream of execution is "dead".
  cpu::self()->running_thread->is_alive = false;

  // Free all the threads waiting for this thread to join.
  while(!cpu::self()->running_thread->waiting_on_completion.empty()){
    ready_queue.push(cpu::self()->running_thread->waiting_on_completion.front());
    cpu::self()->running_thread->waiting_on_completion.pop();

    // Wake up a sleeping cpu for each new ready thread.
    wake_cpu();
  }

  // Run the next ready thread, otherwise put the cpu to sleep.
  cpu_set();
}

cpu::cpu(thread_startfunc_t func, uintptr_t arg){

  assert_interrupts_disabled();

  // Accquire the guard before creating cpu object.
  while (cpu::guard.exchange(true, std::memory_order_acquire)) {}

  // Create a ptr to the cpu object being constructed.
  my_cpu_ptr = this;

  // Assign this cpu an ID
  my_cpu_ptr->cpu_id = cpu_count;
  cpu_count++;

  // Creating the ucontext_t for cpu_sleep_ptr
  makecontext(cpu_sleep_ptr.get(), cpu_sleep_sbptr.get(), STACK_SIZE, cpu_sleep, 0);

  // Update handle interrupt vector.
  cpu::interrupt_vector_table[cpu::TIMER] = static_cast<void (*)()>(handle_timed_interrupts);
  cpu::interrupt_vector_table[cpu::IPI] = static_cast<void (*)()>(handle_ipi_interrupts);

  // Check to see if this cpu was passed a valid function.
  // Creates the initial "parent" thread if func is valid.
  // If func not valid, call cpu_sleep();

  try {

    if(func != nullptr){
      std::shared_ptr<TCB> parent_TCB_ptr = std::make_shared<TCB>();
      parent_TCB_ptr->thread_ID = thread_count;
      parent_TCB_ptr->func = func;
      parent_TCB_ptr->arg = arg;
      parent_TCB_ptr->is_alive = true;
      makecontext(parent_TCB_ptr->ucp.get(), parent_TCB_ptr->stack_base_ptr.get(), STACK_SIZE, initialize_thread, 0); 
      thread_count++; 

      // Set context to the parent thread
      cpu::self()->running_thread = parent_TCB_ptr;
      setcontext(cpu::self()->running_thread->ucp.get());
      
    } else {
      setcontext(cpu::self()->cpu_sleep_ptr.get());
    }
      
  } catch (const std::bad_alloc& e) {
      cpu::guard.store(false, std::memory_order_release);
      throw;
  }
}