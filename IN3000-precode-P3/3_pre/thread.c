/*
 * Implementation of locks and condition variables
 */

#include "common.h"
#include "util.h"
#include "thread.h"
#include "scheduler.h"
#include "interrupt.h"

void lock_init(lock_t * l)
{
  /*
   * no need for critical section, it is callers responsibility to
   * make sure that locks are initialized only once
   */
  l->status = UNLOCKED;
  l->waiting = NULL;
}

/* Acquire lock whitout critical section (called whitin critical section) */
static void lock_acquire_helper(lock_t * l)
{
  if (l->status == LOCKED) {
    block(&(l->waiting));
  }
  else { // lock is unlocked
    l->status = LOCKED;
  }
}

/** Enter critical section and acquire or block on lock
 *
 * l: a pointer to the lock the currently running thread
 * wants to acquire
 */
void lock_acquire(lock_t * l)
{
  enter_critical();
  rsprintf("Calling lock_acquire on lock %x from process %d \n", (uint32_t)l, current_running->pid);
  lock_acquire_helper(l);
  rsprintf("Lock %x has been successfully acquired by thread %d \n", (uint32_t)l, current_running->pid);
  leave_critical();
}


/** Enter critical section and release lock
 *
 * If there are no waiting threads, it will release the lock.
 * If there are waiting threads, it wlil hand the lock to the
 * first one and unblock it.
 *
 * l: a pointer to the lock the currently running thread
 * wants to acquire
 */
void lock_release(lock_t * l)
{
  enter_critical();
  if (l->waiting != NULL) {
    // Unblock the first thread in the queue
    unblock(&(l->waiting));
  }
  else { // no thread waiting for lock
    l->status = UNLOCKED;
  }
  leave_critical();
}

/* condition functions */

/** Initialize condition variable
 *
 * c: a pointer to the condition variable to be initialized
 */
void condition_init(condition_t * c)
{
  /* Queue is empty in the beginning */
  c->waiting = NULL;
}

/*
 * unlock m and block the thread (enqued on c), when unblocked acquire
 * lock m
 *
 * m: A pointer to a lock held by the currently running thread
 *    This will be released while the thread is blocked, and
 *    re-acquired when the thread is signaled
 * c: A pointer to a condition variable, which the currently
 *    running thread will wait on until it is signaled
 */
void condition_wait(lock_t * m, condition_t * c)
{
  /* It is possible to release the lock before modifying the condition
   * because it is within a critical section and cannot be preempted inbetween
   */
  enter_critical();
  rsprintf("Calling condition_wait. on lock %x from thread %d \n", (uint32_t)m, current_running->pid);
  lock_release(m);
  block(&(c->waiting));

  lock_acquire_helper(m);
  rsprintf("Condition wait for thread %d on lock %x has been successfully completed. \n", current_running->pid, (uint32_t)m);
  leave_critical();
}

/* unblock first thread enqued on c
 *
 * c: A pointer to a condition variable
 */
void condition_signal(condition_t * c)
{
  enter_critical();
  if (c->waiting != NULL) {
    unblock(&(c->waiting));
  }
  leave_critical();
}

/* unblock all threads enqued on c
 *
 * c: A pointer to a condition variable
 */
void condition_broadcast(condition_t * c)
{
  enter_critical();
  while (c->waiting!=NULL) {
    unblock(&(c->waiting));
  }
  leave_critical();
}

/* Semaphore functions. */

/**
 * Initialize semaphore with default values
 *
 * s: Pointer to the semaphore to be initialized
 * value: The initial capacity of the semaphore
 */
void semaphore_init(semaphore_t * s, int value)
{
  s->waiting = NULL;
  s->capacity = value;
}

/**
 * Release semaphore, either incrementing capacity, or unblocking
 * a waiting thread.
 *
 * s: Pointer to the semaphore to be increased
 */
void semaphore_up(semaphore_t * s)
{
  enter_critical();
  if(s->waiting != NULL) {
    // if there are threads waiting for access they should be
    // unblocked first, instead of increasing the capacity
    unblock(&(s->waiting));
  }
  else {
    s->capacity++;
  }
  leave_critical();
}

/**
 * Acquire a sempahore
 *
 * Will block the currently running thread, if there is no capacity
 *
 * s: Pointer to the semaphore to be acquired
 */
void semaphore_down(semaphore_t * s)
{
  enter_critical();
  // resources left in semaphore
  if (s->capacity > 0) {
    s->capacity--;
  }
  // thread has to enter wait queue
  else {
    block(&(s->waiting));
  }
  leave_critical();
}

/*
 * Barrier functions
 * Note that to test these functions you must set NUM_THREADS
 * (kernel.h) to 9 and uncomment the start_addr lines in kernel.c.
 */

/*
 * Initialize barrier with default values
 *
 * b: pointer to the barrier to be initialized
 * n: number of threads that waits at the barrier
 */
void barrier_init(barrier_t * b, int n)
{
  b->waiting = NULL;
  b->counter = n;
}

/* Wait at barrier until all n threads reach it
 *
 * If the currently thread is the last needed thread,
 * it will unblock all waiting threads and continue
 * execution as normal.
 *
 * b: The barrier that the currently running thread will wait at
 */
void barrier_wait(barrier_t * b)
{
  enter_critical();
  b->counter--;
  /* barrier is missing threads, this one needs to block */
  if (b->counter > 0) {
    block(&(b->waiting));
  }
  /* no threads to wait on, unblock all and reset counter*/
  else {
    while(b->waiting != NULL) {
      unblock(&(b->waiting));
      b->counter++;
    }
    b->counter++; /* active thread was not counted yet */
  }
  leave_critical();
}
