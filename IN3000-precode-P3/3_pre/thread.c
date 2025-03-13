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
}

void lock_acquire(lock_t * l)
{
}


void lock_release(lock_t * l)
{
}

/* condition functions */

void condition_init(condition_t * c)
{
}

/*
 * unlock m and block the thread (enqued on c), when unblocked acquire
 * lock m
 */
void condition_wait(lock_t * m, condition_t * c)
{
}

/* unblock first thread enqued on c */
void condition_signal(condition_t * c)
{
}

/* unblock all threads enqued on c */
void condition_broadcast(condition_t * c)
{
}

/* Semaphore functions. */
void semaphore_init(semaphore_t * s, int value)
{
}

void semaphore_up(semaphore_t * s)
{
}

void semaphore_down(semaphore_t * s)
{
}

/*
 * Barrier functions
 * Note that to test these functions you must set NUM_THREADS
 * (kernel.h) to 9 and uncomment the start_addr lines in kernel.c.
 */

/* n = number of threads that waits at the barrier */
void barrier_init(barrier_t * b, int n)
{
}

/* Wait at barrier until all n threads reach it */
void barrier_wait(barrier_t * b)
{
}
