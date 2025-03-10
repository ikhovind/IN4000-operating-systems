/*  scheduler.c
  Best viewed with tabs set to 4 spaces.
*/
#include "common.h"
#include "kernel.h"
#include "scheduler.h"
#include "util.h"

uint64_t context_switch_start = 0;
uint64_t context_switch_end = 0;

#define MHZ 2000 /* CPU clock rate */
#define CONTEXT_SWITCH_TICK_Y 17
#define CONTEXT_SWITCH_NS_Y 18


/* Call scheduler to run the 'next' process */
void yield(void) {

    /* Measures time it took to perform the last context switch.
     * Prints it to screen, above all the threads and processes.
     *
     * Print at beginning of yield, to avoid issues seen when
     * printing later. Probably due to modifying the stack.
     *
     * check that we have initialized both variables, to avoid wrong data in the initial run
     *
     * Add blank padding to the end of the string to overwrite any previous data.
     */
    if (context_switch_start != 0 && context_switch_end != 0) {
        uint64_t context_switch_duration = context_switch_end - context_switch_start;
        scrprintf(CONTEXT_SWITCH_TICK_Y, 0, "Duration of last context switch (in ticks): %d       ", context_switch_duration);
        // 2 000 MHz = 2 000 000 000 Hz
        // 2 000 000 000 / s
        // 2 000 000 000 / 10^9 ns = 2 ticks per nanosecond
        // Therefore shift right by 1 to divide by two
        uint64_t csd_useconds = context_switch_duration >> 1;
        scrprintf(CONTEXT_SWITCH_NS_Y, 0, "Duration of last context switch (nanoseconds): %d        ", csd_useconds);
    }

    context_switch_start = get_timer();

   rsprintf("about to save fp registers \n");
    __asm__ volatile (
        "fxsave %0"
        : "=m" (current_running->fp_regs)
        :
        : "memory"
    ); // save fp registers

    asm volatile (
        "pushal\n"        // Push all general-purpose registers onto the stack
        "pushfl\n"        // Push the EFLAGS register onto the stack
        "movl $1f, %0\n"  // Save the return address, marked by label, into the PCB
        : "=r" (current_running->instruction_pointer)
        :
        : "memory"
    );
    // Save segment registers, in case they are needed.
    // No need to push code segment, because it will always be set
    // according to the currently running code (the code in scheduler.c)
    __asm__ volatile (
        "push %%ds\n"
        "push %%es\n"
        "push %%fs\n"
        "push %%gs\n"
        "push %%ss\n"
        :
        :
        : "memory"
    );
    // Save stack
    asm volatile (
        "movl %%esp, %0\n"
        "movl %%ebp, %1\n"
        : "=r" (current_running->k_stack_pointer), "=r" (current_running->k_base_pointer)
        :
        : "memory"
    );

    scheduler();

    // This is the label we return to after invoking dispatch()
    asm volatile ("1:");

    // restore state again
    __asm__ volatile (
        "pop %%ss\n"
        "pop %%gs\n"
        "pop %%fs\n"
        "pop %%es\n"
        "pop %%ds\n"
        :
        :
        : "memory"
    );

    asm volatile (
        "popfl\n"
        "popal\n"
        :
        :
        : "memory"
    );
    asm volatile (
        "fxrstor %0"
        :
        : "m" (current_running->fp_regs)
        : "memory"
    );

    context_switch_end = get_timer();
    return; // no jump needed with correct stack setup at this point
}


/**
 * Rotate the linked list of processes in a round-robin fashion.
 *
 * Goes from: p1 -> p2 -> p3 -> p4
 *
 * To: p2 -> p3 -> p4 -> p1
 *
 * Works with only a single process in the ready queue.
 */
void rotate_round_robin(void) {
    pcb_t *curr = current_running;
        while (curr->next != NULL)
            curr = curr->next;

        // Move the first node to the last
        curr->next = current_running;
        curr = curr->next;
        current_running = current_running->next;
        curr->next = NULL;

    pcb_t* old = 0;
    pcb_t* iterator = current_running;

    // It is doubly linked, to handle the pointers going backwards
    while (iterator != NULL) {
        if (old != 0) {
            iterator->previous = old;
        }
        old = iterator;
        iterator = iterator->next;
    }
}

/**
 * Remove the first element of the ready queue.
 *
 * Used after a process has exited or a thread has been blocked.
 */
void remove_first_element(void) {
    pcb_t* old = current_running;
    current_running = current_running->next;
    old->next = NULL;
    if (current_running != NULL) {
        current_running->previous = NULL;
    }
}

/* The scheduler picks the next job to run, and removes blocked and exited
 * processes from the ready queue, before it calls dispatch to start the
 * picked process.
 */
void scheduler(void) {
    switch (current_running->status) {
        case STATUS_FIRST_TIME:
            rsprintf("Scheduler entering case first time \n");
            break;
        case STATUS_READY: // do nothing
            rsprintf("Scheduler entering case ready \n");
            rotate_round_robin();
            break;
        case STATUS_BLOCKED:
            rsprintf("Scheduler entering case blocked \n");
            remove_first_element();
            break;
        case STATUS_EXITED:
            rsprintf("Scheduler entering case exited \n");
            remove_first_element();
    }
    /* catch exception when ready queue is empty (hangs) 
     * NOTE: This will never happen in this case because there will always be something running.
     *       Still nice to have.
     */
    if (current_running == NULL) {
        rsprintf("Ready queue empty, nothing to dispatch. \n");
        while(1);
    }

    rsprintf("Scheduler dispatches: %d\n", current_running->pid);
    dispatch();
}

/* dispatch() does not restore gpr's it just pops down the kernel_stack,
 * and returns to whatever called scheduler (which happens to be
 * scheduler_entry, in entry.S).
 */
void dispatch(void) {
    // If it is the first time, set the status to ready and user stack for processes, kernel stack for threads
    if (current_running->status == STATUS_FIRST_TIME) {
        current_running->status = STATUS_READY;
        if (current_running->type == PROCESS) {
            asm volatile (
                "movl %0, %%esp\n\t"
                "movl %1, %%ebp\n\t"
                :
                : "r" (current_running->stack_pointer), "r" (current_running->base_pointer)
                : "memory"
            );
        }
        else {
            asm volatile (
                "movl %0, %%esp\n\t"
                "movl %1, %%ebp\n\t"
                :
                : "r" (current_running->k_stack_pointer), "r" (current_running->k_base_pointer)
                : "memory"
            );
        }
    }
    // If it is not the first time, we need to switch to the associated kernel stack, in order
    // to restore state
    else {
    // Restore the stack from PCB
        asm volatile (
            "movl %0, %%esp\n\t"
            "movl %1, %%ebp\n\t"
            :
            : "r" (current_running->k_stack_pointer), "r" (current_running->k_base_pointer)
            : "memory"
        );
    }


    // This will either jump to the start of the process (if it is the first time), or back to yield
    // in order to restore state
    asm volatile (
        "jmp *%0\n\t"
        :
        : "r" (current_running->instruction_pointer)
        : "memory"
    );
}

/* Remove the current_running process from the linked list so it
 * will not be scheduled in the future
 *
 * No need to save state here, as we will never return to this process
 */
void exit(void) {
    current_running->status = STATUS_EXITED;
    scheduler();
}


/* 'q' is a pointer to the waiting list where current_running should be
 * inserted
 *
 * The lock will yield for the thread after blocking it, in order to
 * save state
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
}

/* Must be called within a critical section.
 * Unblocks the first process in the waiting queue (q), (*q) points to the
 * last process.
 */
void unblock(pcb_t **q) {
    pcb_t* blocked_queue_head = *q;
    pcb_t* last_ready = current_running;
    while (last_ready->next != NULL) {
        last_ready = last_ready->next;
    }
    // insert first pcb of blocked queue at back of ready queue
    last_ready->next = blocked_queue_head;
    blocked_queue_head->status = STATUS_READY;
    // make next blocked thread the queue head
    *q = blocked_queue_head->next;
    // blocked_queue_head is the unblocked thread
    blocked_queue_head->next = NULL;
    blocked_queue_head->previous = last_ready;
}
