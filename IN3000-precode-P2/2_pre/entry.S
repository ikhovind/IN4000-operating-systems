#  entry.S
#  This file contains the code for kernel_entry, as well as
#  scheduler_entry, which saves the context of the current process
#  before calling the scheduler. The file is pre-processed before it
#  is assembled, allowing (among other things) the use of macros
#  and C-style comments.

.data
  .align 4
.text
.code32
  .align 4

# Make symbols visible for ld
.globl  kernel_entry
.globl  scheduler_entry


# void kernel_entry(int fn)
#
# SYSCALL(i) in syslib.c calls this function
# fn = system call number (defined in kernel.h)
#
ke_scratch:
  .long	0
ke_arg: // syscall arg to be used by scheduler entry
  .long	0
kernel_entry:
  # Save eax
  movl	%eax, (ke_scratch)

  # Save argument
  movl	4(%esp), %eax
  movl	%eax, (ke_arg)

  pusha

  # Now it's up to you!

  # SWITCH THE KERNEL STACK EARLY
  # -> read up on accessing struct elements in asm in faq2
  # switching back to user stack happens in scheduler

  # switch to kernel stack will happen in kernel_entry_helper
  # that means the ad

  # Push syscall argument to user stack
  pushl (ke_arg)

  # Call kernel_entry_helper of kernel.c
  call kernel_entry_helper

  popl %eax

  popa

  movl (ke_scratch), %eax

  ret


# This function gets called to enter the scheduler,
# saving registers before doing so.
scheduler_entry:
  cmp $0, (ke_arg)
  jne exit_cmp
  jmp yield
  ret
exit_cmp:
  cmp $1, (ke_arg)
  jne ret_jump
  call exit
ret_jump:
  ret
