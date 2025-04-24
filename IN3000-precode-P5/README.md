<font size="+3">**IN 3000/4000**</font>**<font size="+3">: Operating Systems</font>**  
**<font size="+1">Spring 2021, University of Oslo</font>**

**<font size="+2">Project 5: Virtual Memory</font>**  

* * *

**<font size="+2">Important Dates:</font>**

* Project start: **Wednesday, April 23, 2025 at 14:00**
* Design: **Wednesday, April 30, 2025 at 11:00**
* Program code: **Wednesdayy, May 14, 2025 at 11:00**
* * *

## Important resources for P5

*   [TAs tips and tricks](https://github.uio.no/IN3000/TAs-Tips-and-Tricks)
*   [P5 FAQ](https://github.uio.no/IN3000/TAs-Tips-and-Tricks/blob/master/files/tfaq5.md)
*   [P5 presentation](readme-files/P5.pdf)
*   [Delivery instructions](https://github.uio.no/IN3000/Administrative/blob/master/administrative-faq-for-in3000-and-in4000.pdf)

* * *

This project will implement a simple virtual memory mechanism for the project operating system. The processes will now each execute in a separate **virtual address space**. These address spaces will be protected from each other, so one process may not access or modify data in another address space. Additionally the kernel will also be protected from the processes in a similar manner. In this project the kernel and the kernel threads run in **kernel mode** (privilege level 0) and the processes are executed in **user mode** (privilege level 3).

Your task in this project is to implement a simple, **demand-paged virtual memory system** with a **USB flash drive** taking the place of the hard disk. 

You will need to do the following:  

*   Set up a **two-level page table per process**, the page table will also map (with proper protection) the entire address space of the kernel. Thus, all kernel threads share the same page table.
*   When a page fault happens you will need a **page fault handler** to allocate a physical page frame and fetch the virtual page from the USB flash drive.
*   A **physical page frame allocation scheme** to allocate the physical page frame. When it runs out of physical page frames, it will trigger a **random page replacement policy** to evict a physical page frame to the USB flash drive. Solutions based on other eviction algorithms will **not** be accepted.
*   A **driver support function** which 1-to-1 maps a memory region. It is used by the USB 2.0 driver and is only needed for running the project on hardware. See the project presentation for more details.

We have provided you with two main components to help you with the virtual memory implementation:

*   The user and kernel protection mechanism.
*   The USB mass storage device driver that allow you to write to and read from a USB flash drive synchronously.

Do not be daunted by the large number of files since you are already familiar with many of them, and **the only files that need to be changed are memory.c and memory.h**.  

*   Makefile: A makefile to help you to compile with the right options.
*   asmdefs.c: Tool that generates constants for offsets in C structures (to be used from assembly).
*   bootblock.s: Code for the bootblock of a bootable disk.
*   cantboot.s: Code for the bootblock of a non-bootable disk.
*   common.h: Common constants, macros, and type definitions.
*   createimage.c: Tool to create a bootable operating system image on a USB flash drive.
*   dispatch.S: Dispatch function, written in assembler.
*   dispatch.h: C prototype for the dispatch function.
*   entry.S: Low-level interrupt handler code, used to enter the kernel.
*   interrupt.c: Interrupt handlers.
*   interrupt.h: Header file for interrupt.c.
*   kernel.c: Kernel code.
*   kernel.h: Header file for kernel.c.
*   keyboard.c: Keyboard handling code.
*   keyboard.h: Header file for keyboard.c.
*   mbox.c: The implementation of the mailbox mechanism.
*   mbox.h: Header file for mbox.c.
*   **memory.c**: Allocator for physical memory page frame, page-table handling, and virtual memory mapping.
*   **memory.h**: Header file for memory.c.
*   print.c: Universal print function.
*   print.h: Universal print function prototype.
*   process1.c: The first user process.
*   process2.c: The second user process.
*   process3.c: One of the processes to test the mailboxes.
*   process4.c: The other process used to test the mailboxes.
*   scheduler.c: Scheduler code.
*   scheduler.h: Header file for scheduler.c.
*   shell.c: A primitive shell that uses the keyboard input.
*   sleep.c: Contains functions to allow processes to sleep for some number of milliseconds
*   sleep.h: Header file for sleep.c.
*   syslib.c: System calls.
*   syslib.h:Header file for syslib.c.
*   th.h: Header file of th1.c and th2.c.
*   th1.c: Code of the loader thread and the clock thread.
*   th2.c: Code of two kernel threads to test synchronization primitives.
*   thread.c: Synchronization primitives.
*   thread.h: Header file for thread.c.
*   time.c: Contains routines that detect the CPU speed.
*   time.h: Header file for time.c.
*   usb/*: USB 1.1 device drives.
*   usb/scsi.c: USB flash drive interface.
*   usb/scsi.h: USB flash drive interface prototypes.
*   util.c: Library of useful support routines.
*   util.h: Header file for util.c.
*   proc_start.s: Stable entry point for processes.

Since our entire project will be using the USB flash drive, please do not read/modify the hard disk.

* * *

## Detailed Requirements (must, have to, need to) and Hints (should, may, can)

Before starting this project, you should read carefully chapters 13 and 14 of <span style="font-style: italic;">Protected Mode Software Architecture</span>, Tom Shanley (alternatively Chapters 2-4 of the [Intel Architecture Software Developer's Manual, Volume 3: System Programming Guide](https://www.intel.com/content/dam/www/public/us/en/documents/manuals/64-ia-32-architectures-software-developer-vol-3a-part-1-manual.pdf)) to understand the address translation mechanism so that you can understand how to set up the page tables. As discussed in class, x86 architectures use a two-level table structure with a directory page that has 1024 entries pointing to the actual page tables. You need to understand this structure very well.

In this project, you can make **several assumptions and constraints** to simplify your design and implementation.

*   The amount of memory (number of page frames) available for paging has to be limited so that the memory requirements of your modest number of processes actually triggers paging. The provided code suggest limiting the number of page frames to 33\. This value may need tuning on your part.  

*   You can assume that the physical memory for all user processes is smaller than the size of the reserved virtual memory paging space on a USB flash drive. This assumption will allow you to trigger demand paging.

*   You can simplify the mapping between a virtual address space and the backing store space on the USB flash drive to avoid implementing an allocator. You can use the area allocated on the USB flash drive for the image file as the backing store for each process.  

*   You may assume that processes do not use a heap for dynamic memory allocation.

*   You need to figure out how to initially map your physical memory page frames to run the kernel threads and how to load the code and data of a process into its address space. When the address space for the process is initialized, all the code and data pages for the process are marked as invalid. This will trigger the <tt>page_fault_handler()</tt> to run on the first access to any of these pages. At this time you can allocate a physical page frame and read in the page from the USB.

*   Finally, you may assume that your virtual memory deals with only the data and code pages. All pages of the stack segments are "pinned", they will never be evicted by your page replacement mechanism. This means that you need to perform pinning when you initialize a process's address space. Also, you can assume that physical pages that are allocated to store the page-tables are pinned in memory and do not get paged.

* * *

**<font size="+2">Useful Resources</font>**

*   Protected Mode Software Architecture, Shanley: Chapters 7-12\. Describes segments and protection mechanisms.  

*   Protected Mode Software Architecture, Shanley: Chapters 13 and 14\. Describes virtual memory.
*   Chapter 2 (System Architecture Overview), Chapter 3 (Protected-Mode Memory Management), and Chapter 4 (Protection), [Intel Architecture Software Developer's Manual, Volume 3: System Programming Guide](http://www.ifi.uio.no/~inf3151/doc/25366814.pdf)
*   [Guide to programming with Pentium/Pentium-Pro.](https://github.uio.no/IN3000/TAs-Tips-and-Tricks/blob/master/files/pc-arch.md)
*   [Gcc-inline assembly](https://github.uio.no/IN3000/TAs-Tips-and-Tricks/blob/master/files/gcc-inline-asm.pdf)
*   M-x info under Emacs. Then : gcc -> C extensions -> Extended Asm.
