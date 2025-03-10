/* kernel.h
 *
 * Various definitions used by the kernel and related code.
 * Best viewed with tabs set to 4 spaces.
 */
#ifndef KERNEL_H
  #define KERNEL_H

/* Includes */
 #ifdef TESTING
#include "test_common.h"
#else
#include "common.h"
#endif 

/* Cast 0xf00 into pointer to pointer to function returning void
 * ENTRY_POINT is used in syslib.c to declare 'entry_point'
 */
#define ENTRY_POINT ((void (**)()) 0xf00)

typedef enum {
    PROCESS,
    THREAD,
} process_type_t;

typedef enum {
  STATUS_FIRST_TIME  = 0,
  STATUS_READY,
  STATUS_BLOCKED,
  STATUS_EXITED
} status_t;

/* Constants */
enum {
    /* Number of threads and processes initially started by the kernel. Change
     * this when adding to or removing elements from the start_addr array.
     */
    NUM_THREADS    = 2,
    NUM_PROCS    = 7,
    NUM_TOTAL    = (NUM_PROCS + NUM_THREADS),

    SYSCALL_YIELD  = 0,
    SYSCALL_EXIT,
    SYSCALL_COUNT,

    /* Stack constants */
    STACK_MIN    = 0x10000,
    STACK_MAX    = 0x30000,
    STACK_OFFSET  = 0x1ffc,
    STACK_SIZE    = 0x2000
};

/* Typedefs */


/* The process control block is used for storing various information about
 * a thread or process
 *  16 registers are pushed to stack in following order:
 * [base] eax, ebx, ecx, edx, cs, ds, es, fs, gs, ss, esi, edi, ebp, eip, esp, eflags [top]
 */
typedef struct pcb_t {
    /* Used when job is in the ready queue */
    struct pcb_t *next, *previous;
    uint32_t stack_pointer;
    uint32_t base_pointer;
    uint32_t k_stack_pointer;
    uint32_t k_base_pointer;
    status_t status;
    process_type_t type;
    void* instruction_pointer;
    uint16_t code_segment;
    uint32_t pid;
    uint8_t fp_regs[512] __attribute__((aligned(16)));
} pcb_t;

/* Variables
 * The currently running process, and also a pointer to the ready queue
 */
extern pcb_t *current_running;

/* Prototypes */
void _start(void);
  void kernel_entry(int fn);
  void kernel_entry_helper(int fn);
#endif
