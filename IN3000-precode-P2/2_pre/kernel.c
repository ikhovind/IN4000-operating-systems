/* kernel.c
 * Best viewed with tabs set to 4 spaces.
 */
#include "common.h"
#include "kernel.h"
#include "th.h"
#include "util.h"
#include "scheduler.h"

/* Statically allocate some storage for the pcb's */
pcb_t    pcb[NUM_TOTAL];
/* Ready queue and pointer to currently running process */
pcb_t    *current_running;


/* This is the entry point for the kernel.
 * - Initialize pcb entries
 * - set up stacks
 * - start first thread/process
 */
FUNCTION_ALIAS(kernel_start, _start);
void _start(void) {
  int    i,
      next_stack = STACK_MIN;

  /* Declare entry_point as pointer to pointer to function returning void
   * ENTRY_POINT is defined in kernel h as (void(**)()0xf00)
   */
  void (**entry_point) ()    = ENTRY_POINT;

  /* load address of kernel_entry into memory location 0xf00 */
  *entry_point = kernel_entry;

  clear_screen(0, 0, 80, 25);

  /* RS232 serial print example
   * Using provided bochs configuration you will find the printout
   * in the serial.out file
	*/

  rsprintf("Starting up kernel\n");

  rsprintf("Initializing %d processes and %d threads\n", NUM_PROCS, NUM_THREADS);
  for (int i = 0; i < NUM_TOTAL; i++) {
    pcb_t *current_process = &pcb[i];

    // catch exceptions at head and tail of queue
    current_process->previous = (i>0) ? &pcb[i-1] : NULL;
    current_process->next = (i<NUM_TOTAL-1) ? &pcb[i+1] : NULL;  

    //only processes need a user stack
    if (i < NUM_PROCS) {
      // i+1 because the stack grows downwards so the bp needs to be at the top
      uint32_t u_sp = STACK_MIN + (i+1) * STACK_SIZE;
      current_process->base_pointer = u_sp;
      current_process->stack_pointer = u_sp;
    } else {
      current_process->base_pointer = 0;
      current_process->stack_pointer = 0;
    }

    // in memory, first, come all user stacks then all kernel stacks
    uint32_t k_sp =  STACK_MIN + (NUM_PROCS+i+1) * STACK_SIZE;
    current_process->k_base_pointer = k_sp;
    current_process->k_stack_pointer = k_sp;

    current_process->status = STATUS_FIRST_TIME;
    // type will be hardcoded later
    // instruction pointer has to be hardcoded below
    current_process->pid = i;
  }

  /* 
  * set instruction pointer and type for processes and threads
  */
  pcb_t *current;

  //init process1
  rsprintf("Initializing process1... \n");
  current = &pcb[0];
  current->type = PROCESS_USER_MODE;
  current->instruction_pointer = (void*) 0x10000;
  current->k_base_pointer = 0x12000;
  current->k_stack_pointer = 0x12000;
  current->base_pointer = 0x14000;
  current->stack_pointer = 0x14000;

  current->next = &pcb[1];

  //init process2
  rsprintf("Initializing process2... \n");
  current = &pcb[1];
  current->type = PROCESS_USER_MODE;
  current->instruction_pointer = (void*) 0x12000;

  //init clock_thread
  rsprintf("Initializing clockthread... \n");
  current = &pcb[2];
  current->type = THREAD;
  current->instruction_pointer = clock_thread;
  current->code_segment = 0;

  //init thread2
  rsprintf("Initializing thread2... \n");
  current = &pcb[3];
  current->type = THREAD;
  current->instruction_pointer = thread2;
  
  //init thread3
  rsprintf("Initializing thread3... \n");
  current = &pcb[4];
  current->type = THREAD;
  current->instruction_pointer = thread3;
  
  //init mcpi_thread0
  rsprintf("Initializing mcpi_thread0... \n");
  current = &pcb[5];
  current->type = THREAD;
  current->instruction_pointer = mcpi_thread0;
  
  //init mcpi_thread1
  rsprintf("Initializing mcpi_thread1... \n");
  current = &pcb[6];
  current->type = THREAD;
  current->instruction_pointer = mcpi_thread1;
  
  //init mcpi_thread2
  rsprintf("Initializing mcpi_thread2... \n");
  current = &pcb[7];
  current->type = THREAD;
  current->instruction_pointer = mcpi_thread2;
  
  //init mcpi_thread3
  rsprintf("Initializing mcpi_thread3... \n");
  current = &pcb[8];
  current->type = THREAD;
  current->instruction_pointer = mcpi_thread3;


  /*
  * Start first process
  */
  current_running = &pcb[0];
  rsprintf("Calling scheduler for the first time \n");
  scheduler(); //TODO or dispatch or sth

  while (1);
}

/* Helper function for kernel_entry, in entry.S. Does the actual work
 * of executing the specified syscall.
 * Also switches from user to kernel stack.
 */
void kernel_entry_helper(int fn) {
    // save user stack
    asm volatile (
        "movl %%esp, %0\n"
        "movl %%ebp, %1\n"
        : "=r" (current_running->stack_pointer), "=r" (current_running->base_pointer)
        :
        : "memory"
    );

    // switch to kernel stack
    asm volatile (
        "movl %0, %%esp\n"
        "movl %1, %%ebp\n"
        :
        : "r" (current_running->k_stack_pointer), "r" (current_running->k_base_pointer)
        : "memory"
    );

    scheduler_entry(); // gets arg from ke_arg in entry.S

    // save kernel stack
    asm volatile (
        "movl %%esp, %0\n"
        "movl %%ebp, %1\n"
        : "=r" (current_running->k_stack_pointer), "=r" (current_running->k_base_pointer)
        :
        : "memory"
    );
    // return to user stack as we saved earlier
    asm volatile (
        "movl %0, %%esp\n"
        "movl %1, %%ebp\n"
        :
        : "r" (current_running->stack_pointer), "r" (current_running->base_pointer)
        : "memory"
    );
}

