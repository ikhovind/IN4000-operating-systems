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
        case EBP:
            asm volatile ("movl %%EBP, %0" : "=r" (*value));
            break;
        case ESP:
            asm volatile ("movl %%ESP, %0" : "=r" (*value));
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
        case EBP:
            asm volatile ("movl %0, %%EBP" : : "r" (value));
            break;
        case ESP:
            asm volatile ("movl %0, %%ESP" : : "r" (value));
            break;
    }
}

/* Call scheduler to run the 'next' process */
void yield(void) {
    // saving the kernel stack
    read_register(ESP, &current_running->k_stack_pointer);

    // then invoking the scheduler()
    scheduler();
}


void rotate_round_robin(void) {
    pcb_t* old = current_running;
    current_running = current_running->next;
    old->next = NULL;
    current_running->previous = NULL;

    pcb_t* last = current_running;
    while (last->next != NULL) {
        last = last->next;
    }

    last->next = old;
    old->previous = last;
}

void remove_first_element(void) {
    pcb_t* old = current_running;
    current_running = current_running->next;
    old->next = NULL;
    current_running->previous = NULL;
}

void set_all_as_ready(void) {
    pcb_t* proc = current_running;
    while (proc->next != NULL) {
        proc->status = STATUS_READY;
        proc = proc->next;
    }
}

/* The scheduler picks the next job to run, and removes blocked and exited
 * processes from the ready queue, before it calls dispatch to start the
 * picked process.
 */
void scheduler(void) {
    // current_running has to be placed at the end of the ready queue
    // before this is called
    //
    switch (current_running->status) {
        case STATUS_FIRST_TIME:
            rsprintf("Scheduler entering case first time \n");
            set_all_as_ready();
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
    rsprintf("Scheduler calls dispatch()");
    dispatch();
}

/* dispatch() does not restore gpr's it just pops down the kernel_stack,
 * and returns to whatever called scheduler (which happens to be
 * scheduler_entry, in entry.S).
 */
void dispatch(void) {
    // restore stack
    if (current_running->type == THREAD) {
        write_register( EBP, current_running->k_base_pointer );
        write_register( ESP, current_running->k_stack_pointer );
    }
    else {
        write_register( EBP, current_running->base_pointer );
        write_register( ESP, current_running->stack_pointer );
    }
    rsprintf("Hello :) \n");
    #ifndef TESTING
    __asm__ volatile( "jmp *%0" :: "r" (current_running->instruction_pointer) );
    //__asm__ volatile( "pushl %0" : "=rm" ( current_running->instruction_pointer ) );
    //__asm__ volatile( "ret" );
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
    current_running->status = STATUS_EXITED;
    scheduler();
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
    // blocked_queue_head is the unblocked thread
    blocked_queue_head->next = NULL;
    blocked_queue_head->previous = last_ready;
}
