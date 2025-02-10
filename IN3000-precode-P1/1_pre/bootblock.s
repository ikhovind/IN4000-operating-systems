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
	movw	$DISPLAY_SEGMENT,%bx	
	movw	%bx,%es			
	movw	$0x074b,%es:(0x0)	# Write 'K' in the upper left corner
					#  of the screen

	# set parameters for int 0x13 (read kernel from disk):
	# we want to write the kernel code (on from sector 2 on usb-stick)
	# to the absolute address in memory 0x8000 and onwards

	movb	$0x02, %ah		# specifies function disc read
	movb	$os_size, %al	# numbers of sectors to read (expects os_size <= 63)
	movb	$0x00, %ch		# lower 8 bits of cylinder number (0)
	movb	$0x02, %cl		# [7:6] are upper 2 of cylinder number (0), [5:0] are sector number (2)
	movb	$0x00, %dh		# head number (0)
	# drive number will be set by BIOS
	movw	$0x0000, %bx	# buffer to %bx because circuitry hinders direct write to %es
	movw	%bx, %es		# segment to write to
	movw	$0x8000, %bx	# offset to write to	

	int		$0x13			# interrupt to read from disk and write to 0x08000

	# set segment registers to point to begin of kernel (0x0800)
	movw	$0x0800, %bx 	# buffer to allow writing to segment registers
	movw	%bx, %ds 		# set all segment registers to point to kernel segment
	movw	%bx, %cs
	movw	%bx, %es

	#calculate stack segment, should be directly the next segment in memory after the kernel
	# segments begin at a multiple of 16 bytes, so padding can be realised through 4 logical shifts (integer division by 16)
	# I.	shift os_size 4 times to the right
	# II.	increase this value by one, so it points to the next free 16 bytes
	# III.	add it on top of 0x0800 and load that to $ss
	# (IV.) when calculating the actual address on stack, the segment value will be shifted to the left, therefore adhering to 16 byte boundaries
	movw	os_size, %bx 	# I.
	shrw	$4, %bx			
	addw	$1, %bx			# II.
	addw	$0x0800, %bx	# III.
	movw	%bx, %ss		# (IV.)

	# now set up the stack frame for the kernel
	# the stack should be in the 4KiB directly following the kernel 
	# %sp, %bp should be set to 0x1000, because we reserve 4KiB of stack space and this is just the offset to the stack segment
	movw	$0x1000, %bp	# reserve 4KiB of space in stack segment for use
	movw	$0x1000, %sp	# bp=sp because stack is currently empty



	# long jump to start of OS
	jmp		ptr0x0800:0x0000 # NOTE: this might set %cs itself
	# NOTE: could it be, that setting the segment registers all the way up there is a huge mistake
	# because it messes up the rest of the flow?




forever:
	jmp	forever                 # Loop forever

	# pad to one sector and add magic BIOS number to the end
	.zero 510-(_ start)
	.word 0xaa55

