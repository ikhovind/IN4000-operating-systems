#include <ctype.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define PROGNAME "asmdefs"

#define ASMDEF(stag, member)                                           \
    do {                                                               \
        char name[] = #stag "_" #member;                               \
        char *p = name;                                                \
        while (*p != '\0') {                                           \
            *p = toupper(*p);                                          \
            ++p;                                                       \
        }                                                              \
        if (printf("#define %s %u\n", name,                            \
                   offsetof(struct stag, member)) < 0) {               \
            fprintf(stderr, PROGNAME ": printing to stdout failed\n"); \
            exit(EXIT_FAILURE);                                        \
        }                                                              \
    } while (0);

#include "kernel.h"

int main(void)
{
    ASMDEF(pcb, pid);
    ASMDEF(pcb, is_thread);
    ASMDEF(pcb, user_stack);
    ASMDEF(pcb, kernel_stack);
    ASMDEF(pcb, base_kernel_stack);
    ASMDEF(pcb, disable_count);
    ASMDEF(pcb, preempt_count);
    ASMDEF(pcb, nested_count);
    ASMDEF(pcb, start_pc);
    ASMDEF(pcb, ds);
    ASMDEF(pcb, cs);
    ASMDEF(pcb, fault_addr);
    ASMDEF(pcb, error_code);
    ASMDEF(pcb, swap_loc);
    ASMDEF(pcb, swap_size);
    ASMDEF(pcb, first_time);
    ASMDEF(pcb, priority);
    ASMDEF(pcb, status);
    ASMDEF(pcb, page_fault_count);
    ASMDEF(pcb, yield_count);
    ASMDEF(pcb, int_controller_mask);
    ASMDEF(pcb, wakeup_time);
    ASMDEF(pcb, next_blocked);
    ASMDEF(pcb, page_directory);
    ASMDEF(pcb, next);
    ASMDEF(pcb, previous);

    return EXIT_SUCCESS;
}
