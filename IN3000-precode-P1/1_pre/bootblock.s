# bootblock.s

# .equ symbol, expression. 
# This directive sets the value of symbol to expression
	.equ	BOOT_SEGMENT,0x07c0
	.equ	DISPLAY_SEGMENT,0xb800

.text                  # Code segment
.globl	_start	       # The entry point must be global
.code16                # Real mode

#
# The first instruction to execute in a program is called the entry
# point. The linker expects to find the entry point in the "symbol" _start
# (with underscore).
#
_start:

#
# Do not add any instructions before or in os_size.
#
	
	jmp	over
os_size:
	# area reserved for createimage to write the OS size
	.word	0
	.word	0
over:
	movw	$BOOT_SEGMENT, %bx # FIRST, set data segment to boot segment
	movw	%bx, %ds

	#movw	$DISPLAY_SEGMENT,%bx	
	#movw	%bx,%es			
	#movw	$0x074b,%es:(0x0)	# Write 'K' in the upper left corner
					#  of the screen

	# set parameters for int 0x13 (read kernel from disk):
	# we want to write the kernel code (on from sector 2 on usb-stick)
	# to the absolute address in memory 0x8000 and onwards

	movb	$0x02, %ah	# specifies function disc read
	movb	os_size, %al	# numbers of sectors to read (expects os_size <= 63)
	movb	$0x00, %ch	# lower 8 bits of cylinder number (0)
	movb	$0x02, %cl	# [7:6] are upper 2 of cylinder number (0), [5:0] are sector number (2)
	movb	$0x00, %dh	# head number (0)
	# drive number will be set by BIOS
	movw	$0x0000, %bx	# buffer to %bx because circuitry hinders direct write to %es
	movw	%bx, %es	# segment to write to
	movw	$0x8000, %bx	# offset to write to	

	int	$0x13		# interrupt to read from disk and write to 0x08000

	#debug statement to write the first byte at 0x8000 to screen
	#movw	$DISPLAY_SEGMENT,%bx	
	#movw	%bx,%es			
	#movb	$0x07, %bh # sets color to gray
	#movb	0x0400, %bl # print first byte of loaded OS (at 0x8000)
	#movw	%bx,%es:(0x2)	

	# calculate stack segment, should be directly the next segment in memory after the kernel
	# os_size is in sectors (512 bytes (multiple of 16)), 
	# therefore multiply by 32 to get size of OS in multiples of 16 bytes (segment borders)
	# I.	shift os_size 5 times to the left
	# II.	add this value to 0x0800 (OS starting byte)
	movw	os_size, %bx 	# I.
	shlw	$5, %bx			
	addw	$0x0800, %bx	# II.
	movw	%bx, %ss	

	# now set up the stack frame for the kernel
	# the stack should be in the 4KiB directly following the kernel 
	# %sp, %bp should be set to 0x1000, because we reserve 4KiB of stack space and this is just the offset to the stack segment
	movw	$0x1000, %bp	# reserve 4KiB of space in stack segment for use
	movw	$0x1000, %sp	# bp=sp because stack is currently empty

	# set segment registers to point to 0 because the kernel knows it is being loaded at 0x8000
	movw	$0x0000, %bx 	# buffer to allow writing to segment registers
	movw	%bx, %es
	movw	%bx, %ds 		
	# %cs is set later during the far jump

	# long jump to start of OS
	ljmp	$0x0000, $0x8000 # this will set %cs itself


	# pad to one sector and add magic BIOS number to the end
	.zero 510-(.-_start)
	.word 0xaa55

