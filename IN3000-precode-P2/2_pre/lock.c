/*  lock.c

  Implementation of locks.
  Best viewed with tabs set to 4 spaces.
*/

#include "common.h"
#include "lock.h"
#include "scheduler.h"

void lock_init(lock_t *l) {
    l->state = UNLOCKED;
    l->holder_id = -1;
    l->blocked_queue = NULL;
}

void lock_acquire(lock_t *l) {
    // We cannot be preempted, so this is just a simple check
    if (l->state == UNLOCKED) {
        l->state = LOCKED;
        l->holder_id = current_running->pid;
    } else {
        // add us to the blocked queue
        block(&l->blocked_queue);
        // yield to save state and switch to the next process
        yield();
    }
}

void lock_release(lock_t *l) {
    if (l->blocked_queue == NULL) {
        l->state = UNLOCKED;
        l->holder_id = -1;
    } else {
        // Give the lock to the first process in the blocked queue
        l->holder_id = l->blocked_queue->pid;
        // Then move the thread now holding the lock to the ready queue
        unblock(&l->blocked_queue);
    }
}
