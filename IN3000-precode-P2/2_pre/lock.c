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
    l->blocked_queue = (pcb_t*)0x00;
}

void lock_acquire(lock_t *l) {
    if (l->state == UNLOCKED) {
        l->state = LOCKED;
        l->holder_id = current_running->pid;
    } else {
        block(&l->blocked_queue);
        yield();
    }
}

void lock_release(lock_t *l) {
    if (l->blocked_queue == 0) {
        l->state = UNLOCKED;
        l->holder_id = -1;
    } else {
        l->holder_id = l->blocked_queue->pid;
        // move the first element of the blocked queue to the ready queue
        unblock(&l->blocked_queue);
    }
}
