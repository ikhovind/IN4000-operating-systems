# Makefile for the OS projects.

CC = gcc
LD = ld
AS = as
CPP = cpp

# Address of the kernel, process 1 and process 2
KERNEL_ADDR	= 0x8000
PROC1_ADDR	= 0x10000
PROC2_ADDR	= 0x12000

CCOPTS = -Wall -c -fno-builtin -m32 -fno-stack-protector \
		-fno-defer-pop -march=i386 \
		-DKERNEL_ADDR=$(KERNEL_ADDR) \
		-DPROC1_ADDR=$(PROC1_ADDR) \
		-DPROC2_ADDR=$(PROC2_ADDR)

# Linker flags
LDOPTS = -nostdlib -n -melf_i386 -N

# Common objects used by both the kernel and user processes
COMMON		= util.o print.o

# Objects needed by the processes we'll create. Note that the order in
# which the objects appear, is extremely important -- the object with
# the process' entry point needs to come first and the entry point
# must be the first code in the object file
PROCESS1_OBJS	= proc_start.o process1.o syslib.o $(COMMON)
PROCESS2_OBJS	= proc_start.o process2.o syslib.o $(COMMON)

# Objects needed by the kernel. The object file with the kernel entry
# point must be the first in this list and the entry point must be the
# first code in the object file.
KERNEL_OBJS = entry.o kernel.o scheduler.o dispatch.o interrupt.o \
th1.o th2.o th3.o thread.o time.o philosophers.o barrier_test.o $(COMMON)


# Makefile targets
.PHONY: all usb boot depend clean distclean
all: image

kernel: $(KERNEL_OBJS)
	$(LD) $(LDOPTS) -Ttext $(KERNEL_ADDR) -o $@ $^
	objcopy $@ $@ -G kernel_start

entry.o: entry.S asmsyms.h
	$(CC) $(CCOPTS) -x assembler-with-cpp -o $@ $<

dispatch.o : dispatch.S asmsyms.h pcb_status.h
	$(CC) $(CCOPTS) -x assembler-with-cpp -o $@ $<

asmsyms.h: asmdefs
	./asmdefs > $@

asmdefs: asmdefs.c kernel.h
	$(CC) -m32 -o $@ $<

process1: $(PROCESS1_OBJS)
	$(LD) $(LDOPTS) -Ttext $(PROC1_ADDR) -o $@ $^

process2: $(PROCESS2_OBJS)
	$(LD) $(LDOPTS) -Ttext $(PROC2_ADDR) -o $@ $^

bootblock: bootblock.o kernel
	$(LD) $(LDOPTS) -Ttext 0x0 -Rkernel -o $@ $<

createimage: createimage.o
	$(CC) -o $@ $<

# Create an image to put on the USB stick
image: createimage bootblock kernel process1 process2
	./createimage bootblock kernel process1 process2

# Put the image on the usb (these two stages are independent, as
# both vmware and bochs can run using only the image file stored on
# the harddisk)
boot: image
	dd if=image of=/dev/sdg bs=512

# Figure out dependencies, and store them in the hidden file .depend
depend: .depend

.depend: *.[chS]
	$(CC) $(CCOPTS) -MM -MG *.[cS] > $@

# Clean up!
clean:
	-$(RM) *.o
	-$(RM) asmsyms.h asmdefs
	-$(RM) bootblock createimage image image.lock kernel process1 process2
	-$(RM) .depend
	-$(RM) entry-pp.s

# No, really, clean up!
distclean: clean
	-$(RM) *~
	-$(RM) \#*
	-$(RM) *.bak
	-$(RM) bochsout.txt
	-$(RM) serial.out

# How to compile a C file
%.o:%.c
	$(CC) $(CCOPTS) -o $@ $<

createimage.o:createimage.c
	$(CC) -c -o $@ $<

# How to assemble
%.o:%.s
	$(CC) $(CCOPTS) $<

# Include dependencies (the leading dash prevents warnings if the file
# doesn't exist)
-include .depend
