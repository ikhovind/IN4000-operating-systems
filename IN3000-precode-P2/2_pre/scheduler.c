/*  scheduler.c
  Best viewed with tabs set to 4 spaces.
*/
#include "common.h"
#include "kernel.h"
#include "scheduler.h"
#include "util.h"


/* Call scheduler to run the 'next' process */
void yield(void) {
}


/* The scheduler picks the next job to run, and removes blocked and exited
 * processes from the ready queue, before it calls dispatch to start the
 * picked process.
 */
void scheduler(void) {
    // current_running has to be saved by another function
    // before this is called
    pcb_t* old = current_running;
    current_running = current_running->next;
    old->next = NULL;
}

/* dispatch() does not restore gpr's it just pops down the kernel_stack,
 * and returns to whatever called scheduler (which happens to be
 * scheduler_entry, in entry.S).
 */
void dispatch(void) {
}

/* Remove the current_running process from the linked list so it
 * will not be scheduled in the future
 */
void exit(void) {
}


/* 'q' is a pointer to the waiting list where current_running should be
 * inserted
 */
void block(pcb_t **q) {
    current_running->status = STATUS_BLOCKED;
    pcb_t* queue_head = *q;
    if (queue_head == NULL) {
        *q = current_running;
        current_running->previous = NULL;
    } else {
        pcb_t* last = queue_head;
        while (last->next != NULL) {
            last = last->next;
        }
        last->next = current_running;
        current_running->previous = last;
    }
    scheduler();
}

/* Must be called within a critical section.
 * Unblocks the first process in the waiting queue (q), (*q) points to the
 * last process.
 */
void unblock(pcb_t **q) {
}


