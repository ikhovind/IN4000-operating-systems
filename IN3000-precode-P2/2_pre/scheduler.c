/*  scheduler.c
  Best viewed with tabs set to 4 spaces.
*/
#include "common.h"
#include "kernel.h"
#include "scheduler.h"
#include "util.h"

void read_register(general_register_t reg, uint32_t* value) {
    switch(reg) {
        case EAX:
            asm volatile ("movl %%EAX, %0" : "=r" (*value));
            break;
        case EBX:
            asm volatile ("movl %%EBX, %0" : "=r" (*value));
            break;
        case ECX:
            asm volatile ("movl %%ECX, %0" : "=r" (*value));
            break;
        case EDX:
            asm volatile ("movl %%EDX, %0" : "=r" (*value));
            break;
    }
}

void write_register(general_register_t reg, uint32_t value) {
    switch(reg) {
        case EAX:
            asm volatile ("movl %0, %%EAX" : : "r" (value));
            break;
        case EBX:
            asm volatile ("movl %0, %%EBX" : : "r" (value));
            break;
        case ECX:
            asm volatile ("movl %0, %%ECX" : : "r" (value));
            break;
        case EDX:
            asm volatile ("movl %0, %%EDX" : : "r" (value));
            break;
    }
}

/* Call scheduler to run the 'next' process */
void yield(void) {
    // saving the kernel stack
    asm( "movl %%esp, %0" : "=rm" ( current_running->k_stack_pointer ) );
    
    // moving the thread to the back of the ready queue
    pcb_t* last = current_running;
    while (last->next != NULL) {
        last = last->next;
    }
    last->next = current_running;
    last->next->previous = last;
    // then invoking the scheduler()
    scheduler();
}


/* The scheduler picks the next job to run, and removes blocked and exited
 * processes from the ready queue, before it calls dispatch to start the
 * picked process.
 */
void scheduler(void) {
    // current_running has to be placed at the end of the ready queue
    // before this is called
    if (current_running->status == STATUS_FIRST_TIME) {
        // TODO - set up the stack for the new process
        asm( "movl $0, %%esp" : "=rm" ( current_running->k_stack_pointer ) );
        dispatch();
    }
    else {
        pcb_t* old = current_running;
        current_running = current_running->next;
        old->next = NULL;
        current_running->previous = NULL;
        dispatch();
    }
}

/* dispatch() does not restore gpr's it just pops down the kernel_stack,
 * and returns to whatever called scheduler (which happens to be
 * scheduler_entry, in entry.S).
 */
void dispatch(void) {
    #ifndef TESTING
    asm( "pushl $0" : "=rm" ( current_running->instruction_pointer ) );
    asm( "retf" );
    #endif
}

/* Remove the current_running process from the linked list so it
 * will not be scheduled in the future
 */
#ifndef TESTING
void exit(void) {
#endif
#ifdef TESTING
void testing_exit(void) {
#endif
    pcb_t *old_running = current_running;
    current_running->status = STATUS_EXITED;
    current_running = current_running->next;

    old_running->next = NULL;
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
    pcb_t* blocked_queue_head = *q;
    pcb_t* last_ready = current_running;
    while (last_ready->next != NULL) {
        last_ready = last_ready->next;
    }
    last_ready->next = blocked_queue_head;
    *q = blocked_queue_head->next;
    blocked_queue_head->next = NULL;
    blocked_queue_head->previous = last_ready;
}
