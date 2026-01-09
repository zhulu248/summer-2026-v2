/*
 * cpu.h -- interface to the simulated CPU
 *
 * This interface is used mainly by the thread library.
 * The only part that is used by application programs is cpu::boot().
 *
 * This class is implemented almost entirely by the infrastructure.  The
 * responsibilities of the thread library are to implement the cpu constructor
 * (and any functions you choose to add) and manage interrupt_vector_table
 * (and any variables you choose to add).
 *
 * You may add new variables and functions to this class.  If you add variables
 * to the cpu class, add them at the *end* of the class definition, and do not
 * exceed the 2 KB total size limit for the class.
 *
 * Do not modify any of the given variable and function declarations.
 */

#pragma once

#if !defined(__cplusplus) || __cplusplus < 202000L
#error Please configure your compiler to use C++20 or higher
#endif

#if !defined(__clang__) && defined(__GNUC__) && __GNUC__ < 12
#error Please use g++ version 12 or higher
#endif

#if defined(__clang__) && defined(__clang_major__) && __clang_major__ < 16
#error Please use clang++ version 16 or higher
#endif

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <source_location>
#include <ucontext.h>
#include <queue>
#include <memory>
#include <string>
#include "thread.h"


using interrupt_handler_t = void (*)();
using thread_startfunc_t = void (*)(uintptr_t);


// protection class to handle the enabling/disabling of interrupts in OS functions
class protections{

    public:

        // disables interrupts
        protections();

        // enables interrupts
        ~protections();

};


// TCB 
// Creating a thread instantiates the TCB
// KEY IDEA: the thread does not deallocate the TCB, the scheduler does that 
// (thats why we use shared_ptr for the TCB not unique_ptr)
struct TCB {

    // Shared ptr to ucontext_t (this allocates space for the ucontext_t)
    std::shared_ptr<ucontext_t> ucp = std::make_shared<ucontext_t>();

    // Thread ID
    int thread_ID;

    // This has two states true: (thread stream of execution alive) or false: (stream of execution is done)
    bool is_alive = true;

    // Allocate a stack
    std::shared_ptr<char[]> stack_base_ptr = std::shared_ptr<char[]>(new char[STACK_SIZE]);

    // The function
    thread_startfunc_t func;

    // Argument for func
    uintptr_t arg;

    // Queue for the threads that can continue once a thread finishes
    std::queue<std::shared_ptr<TCB>> waiting_on_completion;
};

// ready queue 
extern std::queue<std::shared_ptr<TCB>> ready_queue;


// used to create the thread ID
extern int thread_count; 


class cpu {
public:
    /*
     * cpu::boot() starts all CPUs in the system.  The number of CPUs is
     * specified by num_cpus.
     * One CPU will call cpu::cpu(func, arg); the other CPUs will call
     * cpu::cpu(nullptr, nullptr).
     *
     * On success, cpu::boot does not return.
     *
     * async, sync, random_seed configure each CPU's generation of timer
     * interrupts (which are only delivered if interrupts are enabled).
     * Timer interrupts in turn cause the current thread to be preempted.
     *
     * The sync and async parameters can generate several patterns of interrupts:
     *
     *     1. async = true: generate interrupts asynchronously every 1 ms.
     *        These are non-deterministic.  
     *
     *     2. sync = true: generate synchronous, pseudo-random interrupts on each
     *        CPU.  You can generate different (but repeatable) interrupt
     *        patterns by changing random_seed.
     *
     * An application will be deterministic if num_cpus=1 && async=false.
     */
    static void boot(unsigned int num_cpus, thread_startfunc_t func, uintptr_t arg,
                     bool async, bool sync, unsigned int random_seed);

    /*
     * interrupt_disable() disables interrupts on the executing CPU.
     *
     * interrupt_enable() and interrupt_enable_suspend() enable interrupts
     * on the executing CPU.
     *
     * interrupt_enable_suspend() atomically enables interrupts and suspends
     * the executing CPU until it receives an interrupt from another CPU.
     * The CPU will ignore timer interrupts while suspended.
     *
     * These functions should only be called by the thread library (not by
     * an application).  They are static member functions because they always
     * operate on the executing CPU.
     *
     * Each CPU starts with interrupts disabled.
     */
    static void interrupt_disable();
    static void interrupt_enable();
    static void interrupt_enable_suspend();

    /*
     * interrupt_send() sends an inter-processor interrupt to the specified CPU.
     * E.g., c_ptr->interrupt_send() sends an IPI to the CPU pointed to by c_ptr.
     */
    void interrupt_send();

    /*
     * The interrupt vector table specifies the functions that will be called
     * for each type of interrupt.  There are two interrupt types: TIMER and
     * IPI.
     */
    static constexpr unsigned int TIMER = 0;
    static constexpr unsigned int IPI = 1;
    interrupt_handler_t interrupt_vector_table[IPI+1];

    static cpu* self();                 // returns pointer to the cpu that
                                        // the calling thread is running on

    /*
     * The infrastructure provides an atomic guard variable, which thread
     * libraries should use to provide mutual exclusion on multiprocessors.
     * The switch invariant for multiprocessors specifies that this guard variable
     * must be true when calling swapcontext.  guard is initialized to false.
     */
    static std::atomic<bool> guard;

    /*
     * Disable the default copy constructor, copy assignment operator,
     * move constructor, and move assignment operator.
     */
    cpu(const cpu&) = delete;
    cpu& operator=(const cpu&) = delete;
    cpu(cpu&&) = delete;
    cpu& operator=(cpu&&) = delete;

    /*
     * The cpu constructor initializes a CPU.  It is provided by the thread
     * library and called by the infrastructure.  After a CPU is initialized, it
     * should run user threads as they become available.  If func is not
     * nullptr, cpu::cpu() also creates a user thread that executes func(arg).
     *
     * On success, cpu::cpu() should not return to the caller.
     */
    cpu(thread_startfunc_t func, uintptr_t arg);

    /************************************************************
     * Add any variables you want here (do not add them above   *
     * interrupt_vector_table).  Do not exceed the 2 KB size    *
     * limit for this class.  Do not add any private variables. *
     *                                                          *
     * Warning: unique_ptr may not pass the is_standard_layout  *
     * assertion on all compilers; use shared_ptr instead.      *
     ************************************************************/
    
    // Points to the cpu object
    cpu *my_cpu_ptr;

    // Points to the runing USER thread (this is always for USER code not OS code)
    std::shared_ptr<TCB> running_thread;
    
    // Points to the old thread (We need this for handling thread ending)
    std::shared_ptr<TCB> old;

    // Points to the ucontext for the cpu_sleep() function
    std::shared_ptr<ucontext_t> cpu_sleep_ptr = std::make_shared<ucontext_t>();

    // Points to the stack for the cpu_sleep() function
    std::shared_ptr<char[]> cpu_sleep_sbptr = std::shared_ptr<char[]>(new char[STACK_SIZE]);

    // For debugging
    int cpu_id;

};

void initialize_thread();


// These Functions handle swapcontext and setcontext
// These should always be called with guard on because they modify the global ready queue
// These should always be called with interrupts disabled because they call set/swap context
void swap_next();
void set_next();

// These functions are for handling cpu setcontext and swapcontext when the cpu checks if there is
// a ready thread available and if not the cpu puts itself to sleep 
void cpu_swap();
void cpu_set();

// This function wakes up the first sleeping cpu on sleeping_cpus and pops it off queue
void wake_cpu();

// This function is used to call interrupt_enable_suspend
void cpu_sleep();

// queue of sleeping cpu ptrs
extern std::queue<cpu*> sleeping_cpus;

static_assert(sizeof(cpu) <= 2048);
static_assert(std::is_standard_layout<cpu>::value);
static_assert(offsetof(cpu, interrupt_vector_table) == 0);

/*
 * libcpu.o provides a customized version of makecontext, which (1) allows callers
 * to not initialize the context with getcontext, (2) allows callers to pass
 * pointers, and (3) hides the internal members of uc_stack.
 */
void makecontext(ucontext_t *ucp, char* stack, unsigned int stack_size, void (*func)(), int argc, ...);

/*
 * assert_interrupts_disabled() and assert_interrupts_enabled() can be used
 * as error checks inside the thread library.  They will assert (i.e. abort
 * the program and dump core) if the condition they test for is not met.
 */
#define assert_interrupts_disabled()                                             \
                assert_interrupts_private(true, std::source_location::current())
#define assert_interrupts_enabled()                                              \
                assert_interrupts_private(false, std::source_location::current())

/*
 * assert_interrupts_private() is a private function for the interrupt
 * functions.  Your thread library should not call it directly.
 */
void assert_interrupts_private(bool, std::source_location);