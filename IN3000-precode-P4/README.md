
**<font size="+3">IN 3000/4000: Operating Systems</font>**  
**<font size="+1">Spring 2021, University of Oslo</font>**

**<font size="+2">Project 4: Inter-Process Communication and Process Management</font>**

* * *

**<font size="+2">Important Dates:</font>**

* Project start: **Wednesday, March 26, 2025 at 14:00**
* Design: **Wednesday, April 2, 2025 at 11:00**
* Program code: **Wednesday, April 23, 2025 at 11:00**

* * *

## Important resources for P4

*   [TAs tips and tricks](https://github.uio.no/IN3000/TAs-Tips-and-Tricks)
*   [P4 FAQ](https://github.uio.no/IN3000/TAs-Tips-and-Tricks/blob/master/files/tfaq4.md)
*   [P4 presentation](readme-files/P4.pdf)
*   [Delivery instructions](https://github.uio.no/IN3000/Administrative/blob/master/administrative-faq-for-in3000-and-in4000.pdf)

**NOTE: The operating system in this project incorporates a USB driver to dynamically load processes from the storage media. Please note that this driver supports only USB 1.1, so you need to do hardware testing with a USB 1.1 <u>compatible</u> memory stick.**

**NOTE: You may notice that there is a subdirectory named _given_ under 4_pre with four solution object files and a solution image. Their use is described later in this document.**

**After you get the sources, try the provided given/image (make demo to write it to USB). Boot your PC with the demo disk, and 4 threads will be loaded at first, then the loader thread will load the shell. After the shell is running, you can try "ls" in it. You will see 5 process images, process 0 is the shell itself, so don't load it again. Type "load 1", and after the loading finishes you will see a plane flying, then you may try the command "fire" in the shell. Also, you can load 2, 3, and 4\. Note that both 3 and 4 must be loaded to work as intended because they communicate with each other using mail boxes.**

**Do the three parts separately by using the ipc, pm and int make targets, and test them _together_ when they are all done.**

## Overview

This project basically consists of two separate parts. The first part is the message passing mechanism, and the other is process management.

In this project, we introduce the **user mode**, and the files we hand out demonstrates how to do this, and how to switch between user and kernel mode. Check out the file kernel.c for details.

### Message Passing

Message passing allows processes to communicate with each other by sending and receiving messages.

We will add support for the keyboard using message passing.

You are required to do the following for this part of the assignment:

*   Implement a **mailbox** mechanism as the message passing mechanism. You will have to implement 6 functions, of which 5 are system calls.

<table border="1" width="90%" cellspacing="0" cellpadding="0">

<tbody>

<tr>

<td width="15%" bgcolor="#800000"><font color="#FFFFFF">**Function name**</font></td>

<td width="15%" bgcolor="#800000"><font color="#FFFFFF">**Function type**</font></td>

<td width="70%" bgcolor="#800000"><font color="#FFFFFF">**Description**</font></td>

</tr>

<tr>

<td width="15%" bgcolor="#80FFFF">mbox_init</td>

<td width="15%" bgcolor="#80FFFF">Internal routine</td>

<td width="70%" bgcolor="#80FFFF">Initializes the data structures of all mailboxes in the kernel.</td>

</tr>

<tr>

<td width="15%" bgcolor="#80FFFF">mbox_open</td>

<td width="15%" bgcolor="#80FFFF">System call</td>

<td width="70%" bgcolor="#80FFFF">Opens a mailbox for either mbox_send or mbox_recv.</td>

</tr>

<tr>

<td width="15%" bgcolor="#80FFFF">mbox_close</td>

<td width="15%" bgcolor="#80FFFF">System call</td>

<td width="70%" bgcolor="#80FFFF">Closes a mailbox. When no process uses the mailbox, its data structure will be reclaimed</td>

</tr>

<tr>

<td width="15%" bgcolor="#80FFFF">mbox_send</td>

<td width="15%" bgcolor="#80FFFF">System call</td>

<td width="70%" bgcolor="#80FFFF">Sends a message to the mailbox.</td>

</tr>

<tr>

<td width="15%" bgcolor="#80FFFF">mbox_recv</td>

<td width="15%" bgcolor="#80FFFF">System call</td>

<td width="70%" bgcolor="#80FFFF">Receives a message from a mailbox.</td>

</tr>

<tr>

<td width="15%" bgcolor="#80FFFF">mbox_stat</td>

<td width="15%" bgcolor="#80FFFF">System call</td>

<td width="70%" bgcolor="#80FFFF">Returns the number of messages in the mailbox.</td>

</tr>

</tbody>

</table>

The syntax of these primitives can be found in the header file mbox.h.

*   Implement 3 functions to support keyboard input (in keyboard.c)

    <table border="1" width="90%" cellspacing="0" cellpadding="0">

    <tbody>

    <tr>

    <td width="15%" bgcolor="#800000"><font color="#FFFFFF">**Function name**</font></td>

    <td width="15%" bgcolor="#800000"><font color="#FFFFFF">**Function type**</font></td>

    <td width="70%" bgcolor="#800000"><font color="#FFFFFF">**Description**</font></td>

    </tr>

    <tr>

    <td width="15%" bgcolor="#80FFFF">keyboard_init</td>

    <td width="15%" bgcolor="#80FFFF">Internal routine</td>

    <td width="70%" bgcolor="#80FFFF">Initializes the data structures for managing keyboard input.</td>

    </tr>

    <tr>

    <td width="15%" bgcolor="#80FFFF">getchar</td>

    <td width="15%" bgcolor="#80FFFF">System call</td>

    <td width="70%" bgcolor="#80FFFF">Gets the next keyboard character</td>

    </tr>

    <tr>

    <td width="15%" bgcolor="#80FFFF">putchar</td>

    <td width="15%" bgcolor="#80FFFF">Internal routine</td>

    <td width="70%" bgcolor="#80FFFF">Called by the keyboard interrupt handler to put a character in the keyboard buffer.</td>

    </tr>

    </tbody>

    </table>

    Adding **keyboard** support requires writing an interrupt handler and a getchar() system call. You can treat the interrupt handler as the producer and the processes calling getchar() as the consumers. The interrupt handler simply turns an input character into a message and places it into the proper mailbox, as discussed in the class. The getchar() system call can call mbox_recv() from the mailbox to read the input character.

*   We want interrupts to be disabled as infrequently as possible, and this project requires you to **improve the implementation of mutexes and condition variables** to achieve this. However, remember: disabling of interrupts should be **minimized**, but **not eliminated!**  
    To minimize interrupt disabling in the implementation of mutexes and condition variables, you **must** use the the spinlock primitives provided to perform atomic operations. Only when you make a call to a scheduler function (like block and unblock) should you turn the interrupts off.  
    You need to add code to the file thread.c only.

### <a name="PM">Process Management</a>

This will make our OS look more like a real one. We will add some preliminary process management into the kernel including dynamic process loading which will enable you to actually run a program from a USB drive other than the one you created for booting, i.e., you will have your own program disk (we will have one USB used to boot from, and another USB with the thread and process images). Also for those who always have energy and time, there are plenty of possibilities to Do More in this part.

To load a program dynamically from a USB flash drive, we will have to first agree upon a really simple format for a file system. Our file system is flat and of limited size. It's flat, because there is no directory structures. All files reside in the same root directory. It's of limited size because only one sector will be used as the root directory, and therefore only a limited number of entries can be stored there. A more detailed structure of this simple file system is given in the [next section](#Detail).

USB flash drives use the SCSI interface that we have implemented in <tt>usb/scsi.c</tt>. To access the USB flash drive sectors you should use the <tt>scsi_read()</tt> and <tt>scsi_write()</tt> functions. The functions operate under assumption that there is only one USB flash drive connected to the PC. The default sector size is 512B.

We want to be able to tell the OS to "load" a program from a program disk. The kernel will then read the root directory sector of the disk and find the offset and length of the program, read it into a memory area which is not used, and then allocate a new PCB entry for it. You need to _allocate_ memory for the process, but you do not need to worry about the _deallocation_ of memory when a process exits. (If you have the time and energy to do more you can actually deallocate all the memories used by a process when it exits.)

We will provide you with a utility program similar to createimage, which will create a program disk given a bunch of program images.

You will need to implement the following:

<table border="1" width="100%" cellspacing="0" cellpadding="0">

<tbody>

<tr>

<td width="15%" bgcolor="#800000"><font color="#FFFFFF">**Function name**</font></td>

<td width="15%" bgcolor="#800000"><font color="#FFFFFF">**Function type**</font></td>

<td width="70%" bgcolor="#800000"><font color="#FFFFFF">**Description**</font></td>

</tr>

<tr>

<td width="15%" bgcolor="#80FFFF">loadproc</td>

<td width="15%" bgcolor="#80FFFF">System call</td>

<td width="70%" bgcolor="#80FFFF">Loads the i<sup>th</sup> program on the program disk, creates a new PCB entry and inserts it into the ready list.</td>

</tr>

<tr>

<td width="15%" bgcolor="#80FFFF">readdir</td>

<td width="15%" bgcolor="#80FFFF">System call</td>

<td width="70%" bgcolor="#80FFFF">Reads the program directory from the USB into a given buffer (just read a whole sector).</td>

</tr>

</tbody>

</table>

Check out kernel.c for details.

### <a name="Files">Files for this assignment</a>

You should use the code available at the course web site as a starting point for your project. Don't be daunted by the large number of files since you are already familiar with many of them, and most files do not require to be modified at all. Only the highlighted files below need to be changed:

<table border="1" width="100%" cellspacing="0" cellpadding="0">

<tbody>

<tr>

<td width="15%" bgcolor="#800000"><font color="#FFFFFF">**File name**</font></td>

<td width="60%" bgcolor="#800000"><font color="#FFFFFF">**Description**</font></td>

<td width="10%" bgcolor="#800000"><font color="#FFFFFF">**Need to modify?**</font></td>

<td width="15%" bgcolor="#800000"><font color="#FFFFFF">**For what?**</font></td>

</tr>

<tr>

<td width="15%" bgcolor="#80FFFF">Makefile</td>

<td width="60%" bgcolor="#80FFFF">A makefile with the correct options</td>

<td width="10%" bgcolor="#80FFFF">No</td>

<td width="15%" bgcolor="#80FFFF"> </td>

</tr>

<tr>

<td width="15%" bgcolor="#80FFFF">asmdefs.c</td>

<td width="60%" bgcolor="#80FFFF">Tool that generates constants for offsets in C structures (to be used from assembly)</td>

<td width="10%" bgcolor="#80FFFF">No</td>

<td width="15%" bgcolor="#80FFFF"> </td>

</tr>

<tr>

<td width="15%" bgcolor="#80FFFF">dispatch.S</td>

<td width="60%" bgcolor="#80FFFF">Dispatch function, written in assembler</td>

<td width="10%" bgcolor="#80FFFF">No</td>

<td width="15%" bgcolor="#80FFFF"> </td>

</tr>

<tr>

<td width="15%" bgcolor="#80FFFF">dispatch.h</td>

<td width="60%" bgcolor="#80FFFF">C prototype for the dispatch function</td>

<td width="10%" bgcolor="#80FFFF">No</td>

<td width="15%" bgcolor="#80FFFF"> </td>

</tr>

<tr>

<td width="15%" bgcolor="#80FFFF">bootblock.s</td>

<td width="60%" bgcolor="#80FFFF">Code for the bootblock that handles arbitrary size image files and also switches the machines into protected-mode and creates a flat address space for you.</td>

<td width="10%" bgcolor="#80FFFF">No</td>

<td width="15%" bgcolor="#80FFFF"> </td>

</tr>

<tr>

<td width="15%" bgcolor="#80FFFF">cantboot.s</td>

<td width="60%" bgcolor="#80FFFF">Bootblock for program disks, that prints a message if you try to boot using the disk</td>

<td width="10%" bgcolor="#80FFFF">No</td>

<td width="15%" bgcolor="#80FFFF"> </td>

</tr>

<tr>

<td width="15%" bgcolor="#80FFFF">createimage.c</td>

<td width="60%" bgcolor="#80FFFF">Your tool to create a bootable operating system image on a USB flash drive</td>

<td width="10%" bgcolor="#80FFFF">No</td>

<td width="15%" bgcolor="#80FFFF"> </td>

</tr>

<tr>

<td width="15%" bgcolor="#80FFFF">entry.S</td>

<td width="60%" bgcolor="#80FFFF">Low-level interrupt handler code, used to enter the kernel</td>

<td width="10%" bgcolor="#80FFFF">No</td>

<td width="15%" bgcolor="#80FFFF"> </td>

</tr>

<tr>

<td width="15%" bgcolor="#AEFFAE">kernel.c</td>

<td width="60%" bgcolor="#AEFFAE">Kernel code</td>

<td width="10%" bgcolor="#AEFFAE">Yes</td>

<td width="15%" bgcolor="#AEFFAE">PM</td>

</tr>

<tr>

<td width="15%" bgcolor="#80FFFF">kernel.h</td>

<td width="60%" bgcolor="#80FFFF">Includes some useful prototypes</td>

<td width="10%" bgcolor="#80FFFF">No</td>

<td width="15%" bgcolor="#80FFFF"> </td>

</tr>

<tr>

<td width="15%" bgcolor="#80FFFF">scheduler.c, .h</td>

<td width="60%" bgcolor="#80FFFF">Scheduler code</td>

<td width="10%" bgcolor="#80FFFF">No</td>

<td width="15%" bgcolor="#80FFFF"> </td>

</tr>

<tr>

<td width="15%" bgcolor="#80FFFF">interrupt.c, .h</td>

<td width="60%" bgcolor="#80FFFF">Interrupt handlers</td>

<td width="10%" bgcolor="#80FFFF">No</td>

<td width="15%" bgcolor="#80FFFF"> </td>

</tr>

<tr>

<td width="15%" bgcolor="#AEFFAE"><font color="#000000">keyboard.c</font></td>

<td width="60%" bgcolor="#AEFFAE"><font color="#000000">Keyboard handling code</font></td>

<td width="10%" bgcolor="#AEFFAE"><font color="#000000">Yes</font></td>

<td width="15%" bgcolor="#AEFFAE">IPC</td>

</tr>

<tr>

<td width="15%" bgcolor="#80FFFF">keyboard.h</td>

<td width="60%" bgcolor="#80FFFF">Header file for keyboard.c</td>

<td width="10%" bgcolor="#80FFFF">No</td>

<td width="15%" bgcolor="#80FFFF"> </td>

</tr>

<tr>

<td width="15%" bgcolor="#AEFFAE">mbox.c</td>

<td width="60%" bgcolor="#AEFFAE">Template for the mailbox code</td>

<td width="10%" bgcolor="#AEFFAE">Yes</td>

<td width="15%" bgcolor="#AEFFAE">IPC</td>

</tr>

<tr>

<td width="15%" bgcolor="#80FFFF">mbox.h</td>

<td width="60%" bgcolor="#80FFFF">Header file for mbox.c</td>

<td width="10%" bgcolor="#80FFFF">No</td>

<td width="15%" bgcolor="#80FFFF"> </td>

</tr>

<tr>

<td width="15%" bgcolor="#80FFFF">common.h</td>

<td width="60%" bgcolor="#80FFFF">Common definitions between the kernel and user processes</td>

<td width="10%" bgcolor="#80FFFF">No</td>

<td width="15%" bgcolor="#80FFFF"> </td>

</tr>

<tr>

<td width="15%" bgcolor="#80FFFF">thread.h</td>

<td width="60%" bgcolor="#80FFFF">Includes the prototypes of lock and synchronization primitives</td>

<td width="10%" bgcolor="#80FFFF">No</td>

<td width="15%" bgcolor="#80FFFF"> </td>

</tr>

<tr>

<td width="15%" bgcolor="#AEFFAE">thread.c</td>

<td width="60%" bgcolor="#AEFFAE">Synchronization primitive implementations</td>

<td width="10%" bgcolor="#AEFFAE">Yes</td>

<td width="15%" bgcolor="#AEFFAE">Interrupt disabling</td>

</tr>

<tr>

<td width="15%" bgcolor="#80FFFF">th.h</td>

<td width="60%" bgcolor="#80FFFF">Header file ofth1.candth2.c</td>

<td width="10%" bgcolor="#80FFFF">No</td>

<td width="15%" bgcolor="#80FFFF"> </td>

</tr>

<tr>

<td width="15%" bgcolor="#80FFFF">th1.c</td>

<td width="60%" bgcolor="#80FFFF">Source for the kernel thread th1</td>

<td width="10%" bgcolor="#80FFFF">No</td>

<td width="15%" bgcolor="#80FFFF"> </td>

</tr>

<tr>

<td width="15%" bgcolor="#80FFFF">th2.c</td>

<td width="60%" bgcolor="#80FFFF">Source for the two kernel threads used to test synchronization primitives</td>

<td width="10%" bgcolor="#80FFFF">No</td>

<td width="15%" bgcolor="#80FFFF"> </td>

</tr>

<tr>

<td width="15%" bgcolor="#80FFFF">print.c, .h</td>

<td width="60%" bgcolor="#80FFFF">Universal print function</td>

<td width="10%" bgcolor="#80FFFF">No</td>

<td width="15%" bgcolor="#80FFFF"> </td>

</tr>

<tr>

<td width="15%" bgcolor="#80FFFF">process1.c</td>

<td width="60%" bgcolor="#80FFFF">Source for user process1</td>

<td width="10%" bgcolor="#80FFFF">No</td>

<td width="15%" bgcolor="#80FFFF"> </td>

</tr>

<tr>

<td width="15%" bgcolor="#80FFFF">process2.c</td>

<td width="60%" bgcolor="#80FFFF">Source for user process2</td>

<td width="10%" bgcolor="#80FFFF">No</td>

<td width="15%" bgcolor="#80FFFF"> </td>

</tr>

<tr>

<td width="15%" bgcolor="#80FFFF">process3.c</td>

<td width="60%" bgcolor="#80FFFF">Source for one of the processes used to test the mailbox mechanism</td>

<td width="10%" bgcolor="#80FFFF">No</td>

<td width="15%" bgcolor="#80FFFF"> </td>

</tr>

<tr>

<td width="15%" bgcolor="#80FFFF">process4.c</td>

<td width="60%" bgcolor="#80FFFF">Source for the other process used to test the mailbox mechanism</td>

<td width="10%" bgcolor="#80FFFF">No</td>

<td width="15%" bgcolor="#80FFFF"> </td>

</tr>

<tr>

<td width="15%" bgcolor="#80FFFF">shell.c</td>

<td width="60%" bgcolor="#80FFFF">A primitive shell that uses the keyboard input.</td>

<td width="10%" bgcolor="#80FFFF">No</td>

<td width="15%" bgcolor="#80FFFF"> </td>

</tr>

<tr>

<td width="15%" bgcolor="#80FFFF">util.c, .h</td>

<td width="60%" bgcolor="#80FFFF">Useful routines</td>

<td width="10%" bgcolor="#80FFFF">No</td>

<td width="15%" bgcolor="#80FFFF"> </td>

</tr>

<tr>

<td width="15%" bgcolor="#80FFFF">syslib.c, .h</td>

<td width="60%" bgcolor="#80FFFF">System calls.</td>

<td width="10%" bgcolor="#80FFFF">No</td>

<td width="15%" bgcolor="#80FFFF"> </td>

</tr>

<tr>

<td width="15%" bgcolor="#80FFFF">usb/*</td>

<td width="60%" bgcolor="#80FFFF">USB 1.1 drivers</td>

<td width="10%" bgcolor="#80FFFF">No</td>

<td width="15%" bgcolor="#80FFFF"> </td>

</tr>

<tr>

<td width="15%" bgcolor="#80FFFF">usb/scsi.c, .h</td>

<td width="60%" bgcolor="#80FFFF">Interface to access the USB flash drive</td>

<td width="10%" bgcolor="#80FFFF">No</td>

<td width="15%" bgcolor="#80FFFF"> </td>

</tr>

<tr>

<td width="15%" bgcolor="#80FFFF">sleep.c, .h</td>

<td width="60%" bgcolor="#80FFFF">Millisecond-resolution sleep function. Has support in the scheduler to avoid busy-wait.</td>

<td width="10%" bgcolor="#80FFFF">No</td>

<td width="15%" bgcolor="#80FFFF"> </td>

</tr>

<tr>

<td width="15%" bgcolor="#80FFFF">memory.c, .h</td>

<td width="60%" bgcolor="#80FFFF">Functions for allocation of physical pages of memory</td>

<td width="10%" bgcolor="#80FFFF">No</td>

<td width="15%" bgcolor="#80FFFF"> </td>

</tr>

<tr>

<td width="15%" bgcolor="#80FFFF">paging.c, .h</td>

<td width="60%" bgcolor="#80FFFF">Code to set up a simple page table</td>

<td width="10%" bgcolor="#80FFFF">No</td>

<td width="15%" bgcolor="#80FFFF"> </td>

</tr>

<tr>

<td width="15%" bgcolor="#80FFFF">time.c, .h</td>

<td width="60%" bgcolor="#80FFFF">Contains routines that detect the CPU speed</td>

<td width="10%" bgcolor="#80FFFF">No</td>

<td width="15%" bgcolor="#80FFFF"> </td>

</tr>

<tr>

<td width="15%" bgcolor="#80FFFF">proc_start.s</td>

<td width="60%" bgcolor="#80FFFF">Stable entry point for processes</td>

<td width="10%" bgcolor="#80FFFF">No</td>

<td width="15%" bgcolor="#80FFFF"> </td>

</tr>

</tbody>

</table>

Since our entire project will be using the USB flash drive, **please do not read/modify the hard disk**.

![](bar.gif)

<table border="0" width="868" cellspacing="0" cellpadding="0">

<tbody>

<tr>

<td width="1"></td>

<td width="861" valign="middle" align="center">

## <a name="Detail">Hints, in more details</a>

</td>

<td width="1" valign="top"></td>

</tr>

</tbody>

</table>

To minimize your effort of debugging, we strongly suggest you first finish the **Message Passing** part before dealing with the **Process Management**, because they are independent.

You will be implementing a simple **mailbox** mechanism that supports variable sized messages. All messages will be delivered in FIFO order. So, the implementation of the mailbox mechanism essentially involves solving the bounded buffer problem discussed in the classes. You can use a Mesa-style monitor to implement the bounded buffer.

The **interrupt handler** needs to handle several interrupts because you have multiple types of interrupts (timer and keyboard, for example). The code in interrupt.c takes care of this, but you should read the code carefully and understand what it is doing.

At this point, you should be able to run your OS. Everything should be running, and running smoothly. For instance, the plane animation should fire a bullet when you type "fire" in your shell while the other threads and processes continue to have progress.

Now you can start doing **process management**.

In the **simple file system** one block is used to hold the process directory. This directory contains one entry per process. Each entry records the offset and size of a process. As shown in the figure below, the disk layout consists of a bootblock, zero or one kernel image, the process directory and zero or more process images.

<table border="1">

<tbody>

<tr>

<td>**Sector**</td>

<td>**Description**</td>

</tr>

<tr>

<td><tt>1</tt></td>

<td><tt>Bootblock</tt></td>

</tr>

<tr>

<td><tt>2 to os_size+1</tt></td>

<td><tt>Kernel image (if present)</tt></td>

</tr>

<tr>

<td><tt>os_size+2</tt></td>

<td><tt>Process dir</tt></td>

</tr>

<tr>

<td><tt>os_size+3</tt></td>

<td><tt>Process 1</tt></td>

</tr>

<tr>

<td><tt>n</tt></td>

<td><tt>Process 2</tt></td>

</tr>

<tr>

<td><tt>m</tt></td>

<td><tt>Process i</tt></td>

</tr>

</tbody>

</table>

To make your life a little bit easier, we will **give you the solution object files** of those four source files that you will be modifying, namely, given/mbox.o, given/keyboard.o, given/thread.o, and given/kernel.o. You can use these given object files to test your program incrementally.

*   To test your IPC code, type "**make ipc**", given/thread.o and given/kernel.o will be used with your version of mbox.o and keyboard.o.
*   To test your interrupt disabling code, type "**make int**".
*   To test your process management code, type "**make pm**".
*   If you modify more than these four files, you will have to make all, or create your own make target. This will be the case when you are doing the extra features.
*   To add user programs, edit the Makefile, and put your user program names after the definition "USER_PROGRAMS = ", then you can type "**make progdisk**" to make a program disk. Of course, you will have to compile and link your user program separately, or you will have to add some targets to the make yourself.
*   To run a demo, which uses the solution image (given/image), run bochs in given/ or write it to USB with "**make demo**".

## Task that *may* give a few extra credits

You should not attempt this before all main tasks are done. It is **not** necessary to complete this task to get a full score on this assignment. It is not possible to get more than a full score. However, this task might make up for a few small mistakes you have made in the main tasks. This is a difficult task and the description is intentionally cryptic: Try to load [this program](4_pre/given/evil_image) on a program disk. What happens? *Implement*. Have Fun!

## Do more

(OBS! No extra credits are given for this, so do it only for your own satisfaction, if the time permits)

Only if time and your energy permits, you can do the enhancements described in this section. They are _not_ mandatory, and you should prioritize on getting the mandatory parts done correctly.

The system is already pretty good with our very primitive loading mechanism, but memory is not reclaimed after a process exits, thus as the system runs and you reload threads and processes, garbage inside your memory will build up, and eventually exhaust your available memory. Clearly, we need a memory management mechanism:

*   **Memory reclamation**: After a process exits or gets killed (if you implement kill, see below), you should free all the memory the process uses, and the PCB entry as well, so that the next newly started process can reuse this memory. You can use any simple (and good) management algorithm, such as First Fit or Best Fit. Also, you can have a fixed-size PCB table in your kernel, so that the user can create no more than this number of processes. _Note: You must implement your own memory manager and a malloc-like and a free-like functions. You can't use the standard malloc() function in C library, because we are not linking against any standard libraries._
*   **Better memory management**: You can allocate each PCB entry dynamically, so that the only limit on the number of processes is the available memory.
*   **PS**: Implement a UNIX-like ps command, so that the user can type "ps" in the shell and view all the processes along with their pids, statuses, and/or any other information you can come up with.
*   **KILL**: Implement a UNIX-like kill command, so that the user can type "kill" in the shell and kill a process specified by its pid. Note: It's okay to not be able to kill a thread, because our threads are linked statically with the kernel. You should take care of locks and condition variables that a process being killed owns. You don't really want to kill a process that already acquires 10 locks. To solve this problem, you might use "delayed killing". When you kill a process you only set its status to KILLED, and the scheduler will allow it continue to run until you are sure that all the locks it owns are release by it. A little hint: the only way that a process can access a lock is by calling mbox system calls.
*   **Suspend/Resume**: Be able to suspend and resume a process.
*   **A cool game**: Create a character-based game, such as Tetris or Breakout.

## Useful resources

*   Chapter 5: Interrupt and Exception Handling, [PentiumPro Family Developer's Manual, Volume 3: Operating System Writer's Manual](http://datasheets.chipdb.org/Intel/x86/Pentium%20Pro/242692_1.PDF)
*   [Guide to programming with Pentium and Pentium-Pro.](https://github.uio.no/IN3000/TAs-Tips-and-Tricks/blob/master/files/pc-arch.md)
*   [Using the GNU Assembler (especially the section specific to 80386): Describes the format and more](https://github.uio.no/IN3000/TAs-Tips-and-Tricks/blob/master/files/as_toc.md)
*   [gcc in-line assembly](https://github.uio.no/IN3000/TAs-Tips-and-Tricks/blob/master/files/gcc-inline-asm.pdf)
*   M-x info under Emacs. Then : gcc -> C extensions -> Extended Asm
*   Protected Mode Software Architecture, Shanley: Chapter 10 and 11
