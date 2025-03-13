**<font size="+3">IN 3000/4000: Operating Systems</font>**  
**<font size="+1">Spring 2021, University of Oslo</font>**

**<font size="+2">Project 3: Preemptive Scheduling</font>**

* * *

**<font size="+2">Important Dates:</font>**

* Project start: **Wednesday, March 12, 2025 at 14:00**
* Design: **Wednesday, March 19, 2025 at 11:00**
* Program code: **Wednesday, March 26, 2025 at 11:00**


* * *

## Important resources for P3

*   [TAs tips and tricks](https://github.uio.no/IN3000/TAs-Tips-and-Tricks)
*   [P3 FAQ](https://github.uio.no/IN3000/TAs-Tips-and-Tricks/blob/master/files/tfaq3.md)
*   [P3 presentation](readme-files/P3.pdf)
*   [Delivery instructions](https://github.uio.no/IN3000/Administrative/blob/master/administrative-faq-for-in3000-and-in4000.pdf)

* * *

The previous project, P2, was a simple but useful non-preemptive, multi-threaded operating system kernel. The main goal of the present project, P3, is to transform the non-preemptive kernel into a **preemptive** kernel. You will also change the system call mechanism from a simple function call to an **interrupt** mechanism as used in contemporary operating systems. Also, you will be required to add **condition variables** and **semaphores** to augment the synchronization primitives designed during the last project.

The kernel of this project and future projects supports both processes and kernel threads. See the description for P2 on how the processes in our project differ from the traditional notion of processes.

In this project, everything still runs in the **kernel** mode. Also note that the delay() function has been removed, and replaced with ms_delay(), which waits the specified number of milliseconds.

You are required to do the following:

*   Develop an **interrupt handler** that invokes the scheduler. This interrupt will be triggered once every **10ms** by a timer.
*   Though this kernel is preemptive the <tt>yield()</tt> call should still work correctly.
*   Use a **software interrupt** to perform system calls. _All of this code is actually given to you as a template._ The system calls (available to _processes_) that are already implemented are <tt>yield(), getpid()</tt> and <tt>exit().</tt> You are required to ensure that these system calls perform correctly even in the presence of the **timer interrupt**.
*   The synchronization primitives for mutual exclusion: <tt>lock_acquire()</tt> and <tt>lock_release()</tt> should continue to work in the presence of preemptive scheduling. Note that these two calls are used only for threads.
*   You need to add **condition variable calls** to the synchronization primitives. These should not rely on other primitives like semaphore calls.
*   You also need to add **semaphore** calls to the synchronization primitives. These should not rely on other primitives like condition variable calls.
*   You must implement a reusable **barrier** using condition variables.

You should use the code available from the course home directory as a starting point for your project. We provide you with 36 files. Don't be daunted by the large number of files since you are already familiar with many of them and also most files do not require to be touched at all. Only a few files (their names are in **bold** face) **need** to be changed, but you **may** change other files proven that you document well your reasons and code.

*   Makefile: A makefile for you to compile with the right options.
*   asmdefs.c: Generates offset labels for PCB structure
*   barrier_test.c: Threads you can use to test your barrier implementation.
*   bootblock.s: Code for the bootblock that handles arbitrary size image files, switches the machine into protected-mode, and creates a flat address space.
*   createimage.c: Tool to create a bootable operating system image on a USB flash drive.
*   dispatch.S: Starts or resumes a process/thread
*   dispatch.h: Dispatch function prototype
*   **entry.S**: Template for you to write assembly code for the timer interrupt. You should also browse the code in this file to gain a deeper understanding on what goes on in the OS.
*   interrupt.c and interrupt.h: The interrupt and exception handlers.
*   kernel.c: Make sure it all works with timer interrupts on.
*   kernel.h: Includes some useful prototypes.
*   scheduler.c: Scheduling, dispatching, blocking and unblocking.
*   scheduler.h:Includes some useful prototypes, and defines a number of macros.
*   common.h: Common definitions between the kernel and user processes.
*   **thread.h**: Includes the prototypes of lock and synchronization primitives. You need to add data structures for condition variables and semaphores.
*   **thread.c:** A template of the synchronization primitive implementations.
*   th.h: header file ofth1.candth2.c.
*   th1.c: Code of the first kernel thread.
*   th2.c: Code of two kernel threads to test synchronization primitives.
*   th3.c: Code of four kernel threads to further test the synchronization primitives.
*   print.c: Universal print function; it is used to implement <tt>rsprintf</tt> and <tt>scrprintf</tt>.
*   print.h: Universal print function prototype
*   proc_start.s: Stable entry point for processes
*   process1.c: A template of the first user process that prints to the second line on the screen.
*   process2.c: A template of the second user process that prints to the 3rd line of the screen.
*   philosophers.c: Threads you can use to test your semaphore implementation.
*   util.h: Contains the prototypes of util.c
*   util.c: Contains useful routines
*   syslib.h: Contains the prototypes of syslib.c
*   syslib.c: A template to implement the stub routines for the system calls.
*   time.c, time.h: Contains routines that detect the CPU speed. The CPU speed is available through the call cpuspeed().

Since our entire project will be using the USB flash drive, **please do not read/modify the hard disk**.

* * *

## Detailed Requirements

This project continues using the **protected-mode** of the CPU and run your code in the **kernel-mode flat address space**. To implement preemptive scheduling, you need to use the timer interrupt mechanism. We have prepared for you most of the code that is required to set up the interrupt descriptor tables (**IDT**) and set up the timer chip. It is useful to understand how it is done so that you can adjust the interrupt frequency. We have provided you with an interrupt handler template. _It is your job to decide what goes into the interrupt handler._

You need to figure out _where you can perform preemptive scheduling_. You need to review the techniques discussed in class. Note that in this project, you can disable interrupts, but you should avoid disabling interrupts for a long period of time (or indefinitely!). In order for processes to make system calls, you will note that the code in **syslib.c** does not make a function call, rather it invokes a software interrupt. The _kernel threads_ should still work in the same way as before, calling the functions in the kernel directly.

To implement **condition variables**, you will need to add two new calls in the kernel (the code will end up in **thread.c**). Also, both condition variable calls and mutual exclusion calls should work correctly in the presence of preemptive scheduling. Implement this as a Mesa-style monitor. You need again to review the techniques discussed in class.

**<font size="+2">Useful Resources</font>**

*   Chapter 5: Interrupt and Exception Handling, [PentiumPro Family Developer's Manual, Volume 3: Operating System Writer's Manual](http://asm.inightmare.org/files/vol-3.pdf)
*   [Guide to programming with Pentium and Pentium-Pro.](https://github.uio.no/IN3000/TAs-Tips-and-Tricks/blob/master/files/pc-arch.md)
*   [Using the GNU Assembler (especially the section specific to 80386): Describes the format and more](https://github.uio.no/IN3000/TAs-Tips-and-Tricks/blob/master/files/as_toc.html)
*   [gcc in-line assembly](https://github.uio.no/IN3000/TAs-Tips-and-Tricks/blob/master/files/gcc-inline-asm.pdf)
*   M-x info under Emacs. Then : gcc -> C extensions -> Extended Asm
*   Protected Mode Software Architecture, Shanley: Chapter 7, 8, 9 and 12\.
