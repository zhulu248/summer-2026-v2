
#include <iostream>
#include <vector>
#include "cpu.h"
#include "thread.h"
#include "mutex.h"
#include "cv.h"

// Stress that CPUs really suspend when ready queue empties and are woken by signals.
// We run phases where a large group blocks on a CV, then a waker releases them in bursts.
// If IPI/sleep is correct, this should complete quickly without busy-wait deadlocks.

static mutex m;
static cv cv1;

static int phase = 0;
static int blocked = 0;
static int progressed = 0;
static const int WORKERS = 24;
static const int PHASES = 5;

static void worker(uintptr_t id) {
  for (int p=0;p<PHASES;p++) {
    m.lock();
    blocked++;
    // Sleep until controller advances phase p
    while (phase < p) cv1.wait(m);
    progressed++;
    m.unlock();
    // Do some fake work and yield
    for (int i=0;i<2;i++) thread::yield();
  }
}

static void controller(uintptr_t) {
  // Spawn workers
  for (int i=0;i<WORKERS;i++) thread t(worker, (uintptr_t)i);
  // Wait until all workers are blocked on phase 0
  while (true) {
    m.lock();
    int b = blocked;
    m.unlock();
    if (b == WORKERS) break;
    
    thread::yield();
  }

  // Advance phases, waking in bursts to create many suspend/wake cycles.
  for (int p=0;p<PHASES;p++) {
    m.lock();
    phase = p;
    // Wake a few first
    for (int i=0;i<WORKERS/3;i++) cv1.signal();
    m.unlock();
    thread::yield();

    // Then wake the rest
    m.lock();
    cv1.broadcast();
    m.unlock();

    // Wait until all workers have progressed past this phase
    while (true) {
      m.lock();
      int prog = progressed;
      m.unlock();
      if (prog >= (p+1)*WORKERS) break;
      thread::yield();
    }
  }

}

int main() {
  cpu::boot(16, controller, 0, false, false, 0);
  return 0;
}
