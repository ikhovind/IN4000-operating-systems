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
    rsprintf("Yielding from process %d\n", current_running->pid + 1);
    switch (current_running->type) {
        case THREAD:
            // Move instruction pointer pushed by function call and code segment to pcb struct
            current_running->instruction_pointer = __builtin_extract_return_addr(__builtin_return_address(0));
            // __asm__ volatile (
            //     "movl (%%esp), %0\n\t" //TODO: is this really the last element??!!
            //     : "=r" (current_running->instruction_pointer)
            // );
            __asm__ volatile (
                "mov %%cs, %0\n\t"
                : "=r" (current_running->code_segment)
            );

            /**
             * Registers pushed onto stack:
             * 1. EAX
             * 2. ECX
             * 3. EDX
             * 4. EBX
             * 5. ESP (original value before pusha)
             * 6. EBP
             * 7. ESI
             * 8. EDI
             */
            // __asm__ volatile (
            //     "pusha"
            // );

            // __asm__ volatile (
            //     "push %%ds\n\t"
            //     "push %%es\n\t"
            //     "push %%fs\n\t"
            //     "push %%gs\n\t"
            //     "push %%ss\n\t"
            //     :
            //     :
            //     : "memory"  // ChatGPT: tells compiler memory (stack) 
            //                 // will be changed during execution
            // );

            // saving the kernel stack
            __asm__ volatile ("movl %%ebp, %0" : "=r" (current_running->k_base_pointer));
            __asm__ volatile ("movl %%esp, %0" : "=r" (current_running->k_stack_pointer));
    }

    // then invoking the scheduler()
    scheduler();
}


void rotate_round_robin(void) {
    // Rotate the list by k nodes
    pcb_t *curr = current_running;
    while (curr->next != NULL) {
        curr = curr->next;
    }

    // Move the first node to the last
    curr->next = current_running;
    curr = curr->next;
    current_running = current_running->next;
    curr->next = NULL;
}

void remove_first_element(void) {
    pcb_t* old = current_running;
    current_running = current_running->next;
    old->next = NULL;
    current_running->previous = NULL;
}

void set_first_as_ready(void) {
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
    rsprintf("Scheduler calls dispatch()\n");
    dispatch();
}

/* dispatch() does not restore gpr's it just pops down the kernel_stack,
 * and returns to whatever called scheduler (which happens to be
 * scheduler_entry, in entry.S).
 */
void dispatch(void) {
    if (current_running->status == STATUS_FIRST_TIME) {
        current_running->status = STATUS_READY;
    }
    else if (current_running->type == THREAD) {
        // print whole pcb:
        rsprintf("Dispatching process: %d\n", current_running->pid + 1);
        rsprintf("Instruction pointer: %x\n", current_running->instruction_pointer);
        rsprintf("next: %x\n", current_running->next);
        rsprintf("prev: %x\n", current_running->previous);
        rsprintf("k stack pointer: %x\n", current_running->k_stack_pointer);
        rsprintf("k base pointer: %x\n", current_running->k_base_pointer);
        rsprintf("code segment: %x\n", current_running->code_segment);
        // typedef struct pcb_t {
        //     /* Used when job is in the ready queue */
        //     struct pcb_t *next, *previous;
        //     uint32_t stack_pointer;
        //     uint32_t base_pointer;
        //     uint32_t k_stack_pointer;
        //     uint32_t k_base_pointer;
        //     status_t status;
        //     process_type_t type;
        //     void* instruction_pointer;
        //     uint16_t code_segment;
        //     uint32_t pid;
        // } pcb_t;
        // Restore stack
        // restore_kernel_context(&current_running->k_base_pointer, &current_running->k_base_pointer);
        __asm__ volatile ("movl %0, %%ebp" : : "r" (current_running->k_base_pointer) : "memory");
        __asm__ volatile ("movl %0, %%esp" : : "r" (current_running->k_stack_pointer) : "memory");
        //
        // // Restore segment registers
        // __asm__ volatile (
        //     "pop %%ss\n\t"
        //     "pop %%gs\n\t"
        //     "pop %%fs\n\t"
        //     "pop %%es\n\t"
        //     "pop %%ds\n\t"
        //     :
        //     :
        //     : "memory"
        // );
        //
        // // Restore all other registers
        // __asm__ volatile (
        //     "popa"
        // );
    }
    else {
        asm volatile ("movl %0, %%ebp" : : "r" (current_running->k_base_pointer));
        asm volatile ("movl %0, %%esp" : : "r" (current_running->k_stack_pointer));
    }

    rsprintf("Jumping to address %x\n", current_running->instruction_pointer);
    __asm__ volatile( "jmp *%0" :: "r" (current_running->instruction_pointer) );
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
