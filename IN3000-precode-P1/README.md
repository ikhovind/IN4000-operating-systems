**<font size="+3">IN 3000/4000: Operating Systems</font>**  
<font size="+1">**Spring 2021, University of Oslo**</font>
<br /> <br />
<B><FONT SIZE="5">Project 1: Bootup Mechanism</FONT></B>

* * *

**<font size="+2">Important dates:</font>**

* Project start: **Wednesday, January 29, 2025 at 14:00**
* Design: **Wednesday, February 6, 2025 at 11:00**
* Program code: **Wednesday, February 19, 2025 at 11:00**

_NOTE: that this is a mandatory assignment, but it will not affect grades._

* * *

## Important resources for P1

*   [TAs tips and tricks](https://github.uio.no/IN3000/TAs-Tips-and-Tricks)
*   [P1 FAQ](https://github.uio.no/IN3000/TAs-Tips-and-Tricks/blob/master/files/tfaq1.md)
*   [P1 presentation](readme-files/P1.pdf)
*   [Delivery instructions](https://github.uio.no/IN3000/Administrative/blob/master/administrative-faq-for-in3000-and-in4000.pdf)

* * *

## Theory questions

These questions are meant to get you started writing and thinking. They are a part of the assignment and answers must be handed in, but you shouldn't use much time on this compared to the design. Answers should be approximately ten lines for each question.

1\. What are the jobs that the bootloader should do?

2\. Draw the memory image after the kernel has been loaded (including the kernel itself and the bootloader), and note and comment important addresses.

* * *

This project involves writing the bootup code for a simple operating system that we will be developing throughout semester. In this project, the bootup code will be in the so called _real mode_ (instead of _protected mode_).

A PC can be booted in two modes: cold boot or warm boot. Cold boot means you power down and power up the machine by pressing the power button of a PC. Warm boot means that you press the <font face="Courier
New,Courier"><ctrl><alt><del></font> keys together. Either way, the PC will reset the processor and run a piece of code in the BIOS to try to read the first sector from the drive that is defined as the first boot drive in the BIOS configuration. If it does not find a boot sector on the drive, it will try to read a boot sector from the next drive as defined in the boot sequence. Once this sector is read in, the CPU will jump to the beginning of the loaded code.

Your job in this project is to implement a **bootloader** and the **createimage** program. The bootloader resides on the boot sector and its responsibility is to load the rest of the operating system image from other sectors to the memory. Createimage is a tool (in this case a Linux tool) to create a bootable operating system image on a USB flash drive. The image will include the bootblock and the rest of the operating system.

You should use the code 1_pre.tar (**tar xvf 1_pre.tar** to unpack**)** as a starting point for your project. We are providing you with these files:

*   **Makefile:** A Makefile to help you compile with the right options.
*   **bootblock.s:** A template for you to write the bootup code.
*   **bootblock.given:** A sample bootblock to test your createimage implementation
*   **bootblock_example.s** Shows some useful examples of assembly code that you can use for inspiration for your bootblock if you like.
*   **createimage.c:** A template for you to write a Linux tool to create a bootable operating system image on a USB flash drive.
*   **createimage.given** An executable Linux tool for you to test your bootblock.s code and validate your createimage.c.
*   **kernel.s:** A minimal kernel to test your bootup code.

_Note that the only files you need to modify in this project are **bootblock.s** and **createimage.c**_.

The entire project will be using the USB flash drive, but **please be careful so you do not modify the hard disk**.

* * *

## Detailed requirements and hints for bootblock.s

This file should contain the code that will be written on the boot sector of the USB flash drive. This has to be written in x86 assembly and should not exceed 512 bytes (1 sector). This code will be responsible for:

*   loading in the rest of the operating system,
*   setting up a stack for the kernel
*   and then invoking it.

You are required to handle kernels of size up to 63 sectors. However, try to make your bootblock handle sizes greater than 63 sectors.

The bootblock gets loaded at 0x07c0:0000\. Your bootblock should load the OS starting at 0x0800:0000\. In real mode, you have 640 KBytes starting at 0x0000:0000\. The low memory area has some system data like the interrupt vectors and BIOS data. So, to avoid overwriting them, you should only use memory above 0x0800:000 for this assignment.

To design and implement this, you need to learn about x86 architecture, CPU resets and how to read a sector from the USB flash drive with BIOS (described below). We have provided you with a trivial and otherwise useless kernel (**kernel.s**) to test whether your implementation works or not.

**Note:** You can assume that the entire OS is less or equal to 63 sectors for this project.

**Useful information:**

*   [Pensumplan](http://www.uio.no/studier/emner/matnat/ifi/INF3151/v16/pensumliste/index.html) (under Manuals) A guide to learn about programming on Pentium/Pentium Pro processors, Intel Architecture Software Developer's Manual
*   [Using the GNU Assembler (especially the section specific to 80386): Describes the format and more](http://sourceware.org/binutils/docs/as/)

* * *

## Detailed requirements/hints for createimage.c

This program is a Linux tool to create a bootable image on a USB flash drive. To make your life a bit easy, we have provided you with a man page (man_createimage.htm).

**Please ignore** the "-vm" option for this project.

**You should read:**

*   The man page of **createimage**, **od**, and **objdump** (see man pages)
*   Protected Mode Software Architecture, Shanley: Chapter 5.

If you want to know a lot about the ELF format, you could have a look at the document below (but this is really too much):

*   [ELF (pdf)](https://github.uio.no/IN3000/TAs-Tips-and-Tricks/blob/master/files/elf.pdf) (pages 1-1 through 1-7 and 2-1 through 2-6): describe the image format

* * *

## Design

For the design, you need to have figured out all the details short of the actual implementation. For **bootblock.s** , you need to know where it gets loaded, how it loads the OS and what other things have to be setup before invoking the kernel. You should remember to include discussions of different ways of doing thing, for example different ways of setting os_size in the bootloader.

* * *

## Low-level Details

### Display memory

During booting, you can write directly to the screen by writing to the display RAM which is mapped starting at 0xb800:0000\. Each location on the screen requires two bytes---one to specify the attribute (**Use 0x07**) and the second for the character itself. The text screen is 80x25 characters. So, to write to <tt>i-</tt><font face="Times New Roman,Times">th</font>row and <tt>j-</tt>th column, you write the 2 bytes starting at offset <tt>((i-1)*80+(j-1))*2</tt>.

So, the following code sequence writes the character 'K' (ascii 0x4b) to the top left corner of the screen.

<dl>

<dd><tt>movw 0xb800,%bx</tt></dd>

<dd><tt>movw %bx,%es</tt></dd>

<dd><tt>movw $0x074b,%es:(0x0)</tt></dd>

</dl>

This code sequence is very useful for debugging.

### BIOS Int 0x13 Function 2

Reads a number of 512 bytes from a disk starting from a specified location. The location is addressed using the cylinder, head, and sector numbers due to backwards compatibility. In order to address a disk sector use the following translation:

<dl>

<dd>cylinder = address / (SPT * HPC)</dd>

<dd>head = (address / SPT) % HPC</dd>

<dd>sector = 1 + address % SPT</dd>

</dl>

Where SPT is the number of sectors per track and HPC is the number of heads per cylinder. The values of SPT and HPC can be obtained using INT 0x13 function 8; however, for this assignment you can assume that SPT = 63 and that you don't need to switch cylinders. The data read is placed into RAM at the location specified by ES:BX. The buffer must be sufficiently large to hold the data.

Called with:

<dl>

<dd>ah = 2</dd>

<dd>al = number of sectors to read, 1 to 128</dd>

<dd>cl[7:6]:ch[7:0] = cylinder number, 0 to 1023, where the notation r[a:b] denotes bits of the register r at positions a to b</dd>

<dd>cl[5:0] = sector number, 1 to 63</dd>

<dd>dh = head number, 0 to 254</dd>

<dd>dl = drive number, 0x80 for a USB flash drive</dd>

<dd>es:bx = pointer where to place information read from a disk</dd>

</dl>

Returns:

<dl>

<dd>ah = return status (0 if successful)</dd>

<dd>al = number of sectors read</dd>

<dd>carry = 0 successful, = 1 if error occurred</dd>

</dl>

### BIOS Int 0x10 Function 0x0e (From Undocumented PC)

This function sends a character to the display at the current cursor position on the active display page. As necessary, it automatically wraps lines, scrolls and interprets some control characters for specific actions. Note : Linefeed is 0x0a and carriage return is 0x0d.

Called with:

<dl>

<dd>ah = 0x0e</dd>

<dd>al = character to write</dd>

<dd>bh = active page number (**Use 0x00**)</dd>

<dd>bl = foreground color (graphics mode only) (**Use 0x02**)</dd>

</dl>

Returns:

<dl>

<dd>character displayed</dd>

</dl>

* * *
