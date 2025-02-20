**<font size="6">IN 3000/4000 : Operating Systems</font>**  
**<font size="4">Spring 2021, University of Oslo</font>**

**<font size="5">Project 2: Non-Preemptive Scheduling </font>**

* * *

**<font size="5">Important Dates:</font>**

* Project start: **Wednesday, February 19, 2025 at 14:00**
* Design: **Wednesday, February 26, 2025 at 11:00**
* Program code: **Wednesday, March 12, 2025 at 11:00**

**_NOTE: The design (P2A) is a mandatory but ungraded assignment. The implementation (P2B) is a mandatory graded assignment and will count towards the final grade._**
* * *

## Important resources for P2

*   [TAs tips and tricks](https://github.uio.no/IN3000/TAs-Tips-and-Tricks)
*   [P2 FAQ](https://github.uio.no/IN3000/TAs-Tips-and-Tricks/blob/master/files/tfaq2.md)
*   [P2 presentation](readme-files/P2.pdf)
*   [Delivery instructions](https://github.uio.no/IN3000/Administrative/blob/master/administrative-faq-for-in3000-and-in4000.pdf)

* * *

With the boot mechanism built in the first project, we can start developing an operating system kernel. The goal of this project is to design and implement **a simple multiprogramming kernel with a non-preemptive scheduler**. Although the kernel will be very primitive, you will be dealing with several main mechanisms and apply techniques that are important for building operating systems supporting multiprogramming.

The kernel of this project and future projects supports both **processes** and **threads**. Note that the processes in this project are different from those in traditional operating systems (like Unix). The processes in this project _share_ a flat address space. The main difference between processes and threads in this project is that a process resides in a separate object file so that it cannot easily address data in another process, whereas threads are linked together with the kernel in a single object file. Letting each process reside in its own object file provide the process with some protection.  In the future, we will develop support for processes with separate address spaces. 

From now on, the kernel will use the **protected mode** of the x86 processors instead of the real mode.  In this project, **everything runs in kernel mode (full privileges)**. 

You are required to do the following:

*   **Initialize** processes and threads including their stack and related kernel data structures.
*   Implement a simple, **non-preemptive scheduler** such that every time a process or thread calls <tt>yield()</tt> or <tt>exit()</tt>, the scheduler picks the next thread and schedules it. As discussed in the class, threads need to explicitly call <tt>yield()</tt> or <tt>exit()</tt>, in order to invoke the scheduler, otherwise a thread can run forever. 
*   Implement a very simple **system call** mechanism. Since the kernel in this project runs in only the kernel mode, the system call mechanism can be a simple jump table. But the basic single-entry system call framework should be in place. You are required to implement two system calls: <tt>yield()</tt> and <tt>exit().</tt>
*   Implement two **synchronization** primitives for mutual exclusion: <tt>lock_acquire()</tt> and <tt>lock_release().</tt> When a lock is released, the first waiting process should automatically receive the lock and be put in the ready queue. To implement <tt>lock_acquire()</tt> and <tt>lock_release(),</tt> the scheduler needs to support <tt>block()</tt> and <tt>unblock()</tt> of threads. These are _not_ system calls, and can only be called from within the OS Kernel.
*   **Measure** the running time of a process/thread context switch.

This project involves several sub-systems in the kernel, e.g., initialization, scheduling, synchronization and system calls, and it is not trivial to understand how all these sub-systems interact to perform the different tasks needed in a multi-programmed kernel. During the design phase, it is important that you obtain a proper understanding of how these components work together. This understanding is obtained via a thorough study of the provided pre-code to map out the intended flow of execution, and by identifying where the parts you implement fit into this picture. You are required to **include in your design document a graph that clearly shows the possible threads of execution through the key functions and sub-systems in the OS**, e.g., during initialization and system calls and between different processes and threads during scheduling and synchronization.

You should use the code available from <tt>2_pre.tar</tt> as a starting point for your project. We provide you with 24 files. Don't be scared by the number of files since you are already familiar with some of them, and you will need to change only 7 of them (listed in **bold face**).

*   Makefile: A makefile to help you compile with the right options.
*   bootblock.s: Code for the bootblock that handles arbitrary size image files, switches the machine into protected-mode, and creates a flat address space.
*   createimage.c: A UNIX tool to create a bootable operating system image on a USB flash drive.
*   **entry.S**: Template for you to write assembly code for the kernel entry.
*   **kernel.h**: Interface for the kernel.
*   **kernel.c:** A template for you to write the implementation of the kernel.
*   **scheduler.h**: Interface for the scheduler.
*   **scheduler.c:** A template for you to write the implementation of the scheduler.
*   common.h: Commonly used definitions.
*   **lock.h**: Interface for the synchronization primitives.
*   **lock.c:** Template for you to write the implementation of the synchronization primitives.
*   th.h: Declaration of threads in th1.c and th2.c.
*   th1.c: Code of the first kernel thread.
*   th2.c: Code of two kernel threads to test the synchronization primitives.
*   th3.c: Code of four kernel threads to further test the synchronization primitives.
*   print.c: Universal print function; it is used to implement <tt>rsprintf</tt> and <tt>scrprintf</tt>.
*   print.h: Universal print function interface.
*   process1.c: A user process.
*   process2.c: Another user process.
*   util.h: Declaration of useful routines like get_timer().
*   util.c: Implementation of the functions declared in util.h.
*   syslib.h: Interface for the kernel functions available to processes.
*   syslib.c: Implementation of the functions declared in syslib.h.
*   proc_start.s: Stable entry point for processes

Since our entire project will be using the USB flash drive, **please do not read/modify the hard disk**.

* * *

## Detailed Requirements and Hints

You need to understand the PCB (Process Control Block) and figure out what you need to store in it. The PCB provided only has fields for the previous and next process, the rest is up to you. Since processes and threads share the same address space in this project, the PCB can be rather simple.

In the template file **kernel.c**, you need to implement the <tt>_start()</tt> function to initialize the processes and threads you wish to run. For example, you need to know at which location in memory the code for a process or a thread starts and where the stack for that process or thread is. Once the required information has been recorded in the appropriate data structures you will need to start the first process or thread. _Note that a process is placed at a fixed location in memory_. This location is different for each process. You can figure this out by looking in the <tt>Makefile.</tt>

The **system call mechanism** should be a _single entry_ mechanism as discussed in the classes. The main difference is that you are not making an entry by using the <tt>INT</tt> instruction to trap into the kernel; you will simply make a procedure call instead. This is because there is no user-mode processes in this project (remember, everything runs in kernel mode). In order to make this mechanism work, you need to understand the stack frame and the calling sequence.

The **synchronization primitives** <tt>lock_acquire()</tt> and <tt>lock_release()</tt> are for threads only. They are not designed to be used by processes to synchronize. However, they need to deal with the PCB data structures to block and unblock threads. An important step is to figure out how to queue blocked threads. Although it is nice to implement the synchronization primitives in the way that works with a preemptive scheduler, it is not required in this project.

Finally, once all this is up and running we would like you to **measure the time taken for a context switch** in your system. To do this you can use a provided function <tt>get_timer()</tt> to get the CPU clock ticks. This call contains basically an one-line assembly instruction that returns the number of clock cycles that have passed since the processor was booted. Note that the value returned is a 64-bit quantity (unsigned long long int). Also, notice that this function will only run on Pentium or newer processors.

**<font size="5">Useful Resources</font>**

*   [Intel Architecture Software Developer's Manual, Volume 1: Basic Architecture](http://www.intel.com/content/dam/www/public/us/en/documents/manuals/64-ia-32-architectures-software-developer-vol-1-manual.pdf)
*   [Intel Architecture Software Developer's Manual, Volume 2a: Instruction Set Reference Manual A-M](http://www.intel.com/content/dam/www/public/us/en/documents/manuals/64-ia-32-architectures-software-developer-vol-2a-manual.pdf)
*   [Intel Architecture Software Developer's Manual, Volume 2b: Instruction Set Reference Manual N-Z](http://www.intel.com/content/dam/www/public/us/en/documents/manuals/64-ia-32-architectures-software-developer-vol-2b-manual.pdf)
*   [Intel Architecture Software Developer's Manual, Volume 3a: System Programming Guide (part 1)](http://www.intel.com/content/dam/www/public/us/en/documents/manuals/64-ia-32-architectures-software-developer-vol-3a-part-1-manual.pdf)
*   [Intel Architecture Software Developer's Manual, Volume 3b: System Programming Guide (part 2)](http://www.intel.com/content/dam/www/public/us/en/documents/manuals/64-ia-32-architectures-software-developer-vol-3b-part-2-manual.pdf)
*   [Using the GNU Assembler (especially the section specific to 80386): Describes the format and more](https://github.uio.no/IN3000/TAs-Tips-and-Tricks/blob/master/files/as_toc.md)
*   M-x info under Emacs. Then : gcc -> C extensions -> Extended Asm
*   Protected Mode Software Architecture, Shanley: Chapter 6.

* * *
