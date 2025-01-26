	.file	"shell.c"
	.text
#APP
	.code16gcc
#NO_APP
	.local	cur_x
	.comm	cur_x,2,2
	.local	cur_y
	.comm	cur_y,2,2
	.local	MAX_X
	.comm	MAX_X,2,2
	.local	MAX_Y
	.comm	MAX_Y,2,2
	.section	.rodata
.LC0:
	.string	"OS P0\n"
.LC1:
	.string	"in3000@bochs: "
.LC2:
	.string	"history"
.LC3:
	.string	"clear"
	.text
	.globl	init
	.type	init, @function
init:
.LFB0:
	.cfi_startproc
	pushl	%ebp
	.cfi_def_cfa_offset 8
	.cfi_offset 5, -8
	movl	%esp, %ebp
	.cfi_def_cfa_register 5
	pushl	%ebx
	subl	$20, %esp
	.cfi_offset 3, -12
	call	__x86.get_pc_thunk.bx
	addl	$_GLOBAL_OFFSET_TABLE_, %ebx
	call	allocator_init@PLT
	subl	$12, %esp
	pushl	$100
	call	history_init@PLT
	addl	$16, %esp
	call	get_vmode@PLT
	movb	%al, -9(%ebp)
	movsbl	-9(%ebp), %eax
	cmpl	$3, %eax
	jg	.L2
	cmpl	$2, %eax
	jge	.L3
	testl	%eax, %eax
	je	.L4
	cmpl	$1, %eax
	je	.L5
	jmp	.L2
.L4:
	movw	$10, MAX_X@GOTOFF(%ebx)
	movw	$10, MAX_Y@GOTOFF(%ebx)
	jmp	.L6
.L5:
	movw	$40, MAX_X@GOTOFF(%ebx)
	movw	$25, MAX_Y@GOTOFF(%ebx)
	jmp	.L6
.L3:
	movw	$80, MAX_X@GOTOFF(%ebx)
	movw	$25, MAX_Y@GOTOFF(%ebx)
	jmp	.L6
.L2:
	movw	$10, MAX_X@GOTOFF(%ebx)
	movw	$10, MAX_Y@GOTOFF(%ebx)
	nop
.L6:
	movw	MAX_X@GOTOFF(%ebx), %ax
	movzwl	%ax, %edx
	movw	MAX_Y@GOTOFF(%ebx), %ax
	movzwl	%ax, %eax
	imull	%edx, %eax
	incl	%eax
	subl	$12, %esp
	pushl	%eax
	call	kzalloc@PLT
	addl	$16, %esp
	movl	%eax, -16(%ebp)
	movw	$0, cur_x@GOTOFF(%ebx)
	movw	$0, cur_y@GOTOFF(%ebx)
	call	clear_screen
	subl	$8, %esp
	pushl	$0
	pushl	$0
	call	set_marker@PLT
	addl	$16, %esp
	subl	$12, %esp
	leal	.LC0@GOTOFF(%ebx), %eax
	pushl	%eax
	call	write_line
	addl	$16, %esp
.L9:
	subl	$12, %esp
	leal	.LC1@GOTOFF(%ebx), %eax
	pushl	%eax
	call	write_line
	addl	$16, %esp
	subl	$12, %esp
	pushl	-16(%ebp)
	call	read_line
	addl	$16, %esp
	movl	%eax, -20(%ebp)
	subl	$8, %esp
	leal	.LC2@GOTOFF(%ebx), %eax
	pushl	%eax
	pushl	-16(%ebp)
	call	strcmp@PLT
	addl	$16, %esp
	testl	%eax, %eax
	jne	.L7
	call	history_write@PLT
.L7:
	subl	$8, %esp
	leal	.LC3@GOTOFF(%ebx), %eax
	pushl	%eax
	pushl	-16(%ebp)
	call	strcmp@PLT
	addl	$16, %esp
	testl	%eax, %eax
	jne	.L9
	call	clear_screen
	jmp	.L9
	.cfi_endproc
.LFE0:
	.size	init, .-init
	.globl	read_line
	.type	read_line, @function
read_line:
.LFB1:
	.cfi_startproc
	pushl	%ebp
	.cfi_def_cfa_offset 8
	.cfi_offset 5, -8
	movl	%esp, %ebp
	.cfi_def_cfa_register 5
	pushl	%ebx
	subl	$20, %esp
	.cfi_offset 3, -12
	call	__x86.get_pc_thunk.bx
	addl	$_GLOBAL_OFFSET_TABLE_, %ebx
	movl	$0, -12(%ebp)
.L14:
	movw	cur_y@GOTOFF(%ebx), %ax
	movzwl	%ax, %edx
	movw	cur_x@GOTOFF(%ebx), %ax
	movzwl	%ax, %eax
	subl	$8, %esp
	pushl	%edx
	pushl	%eax
	call	set_marker@PLT
	addl	$16, %esp
	call	get_char@PLT
	movb	%al, -13(%ebp)
	cmpb	$13, -13(%ebp)
	je	.L11
	movsbl	-13(%ebp), %eax
	subl	$12, %esp
	pushl	%eax
	call	write_char@PLT
	addl	$16, %esp
	movl	-12(%ebp), %eax
	leal	1(%eax), %edx
	movl	%edx, -12(%ebp)
	movl	%eax, %edx
	movl	8(%ebp), %eax
	addl	%eax, %edx
	movb	-13(%ebp), %al
	movb	%al, (%edx)
.L11:
	movsbl	-13(%ebp), %eax
	subl	$12, %esp
	pushl	%eax
	call	history_put@PLT
	addl	$16, %esp
	movw	cur_x@GOTOFF(%ebx), %ax
	movzwl	%ax, %eax
	leal	1(%eax), %edx
	movw	MAX_X@GOTOFF(%ebx), %ax
	movzwl	%ax, %eax
	cmpl	%eax, %edx
	jne	.L12
	movw	cur_y@GOTOFF(%ebx), %ax
	movzwl	%ax, %eax
	leal	1(%eax), %edx
	movw	MAX_Y@GOTOFF(%ebx), %ax
	movzwl	%ax, %ecx
	movl	%edx, %eax
	cltd
	idivl	%ecx
	movl	%edx, %eax
	movw	%ax, cur_y@GOTOFF(%ebx)
.L12:
	movw	cur_x@GOTOFF(%ebx), %ax
	movzwl	%ax, %eax
	leal	1(%eax), %edx
	movw	MAX_X@GOTOFF(%ebx), %ax
	movzwl	%ax, %ecx
	movl	%edx, %eax
	cltd
	idivl	%ecx
	movl	%edx, %eax
	movw	%ax, cur_x@GOTOFF(%ebx)
	cmpb	$13, -13(%ebp)
	je	.L13
	movw	MAX_X@GOTOFF(%ebx), %ax
	movzwl	%ax, %edx
	movw	MAX_Y@GOTOFF(%ebx), %ax
	movzwl	%ax, %eax
	imull	%edx, %eax
	cmpl	%eax, -12(%ebp)
	jl	.L14
.L13:
	movw	$0, cur_x@GOTOFF(%ebx)
	movw	cur_y@GOTOFF(%ebx), %ax
	movzwl	%ax, %eax
	leal	1(%eax), %edx
	movw	MAX_Y@GOTOFF(%ebx), %ax
	movzwl	%ax, %ecx
	movl	%edx, %eax
	cltd
	idivl	%ecx
	movl	%edx, %eax
	movw	%ax, cur_y@GOTOFF(%ebx)
	movw	cur_y@GOTOFF(%ebx), %ax
	movzwl	%ax, %edx
	movw	cur_x@GOTOFF(%ebx), %ax
	movzwl	%ax, %eax
	subl	$8, %esp
	pushl	%edx
	pushl	%eax
	call	set_marker@PLT
	addl	$16, %esp
	movl	-12(%ebp), %edx
	movl	8(%ebp), %eax
	addl	%edx, %eax
	movb	$0, (%eax)
	movl	-12(%ebp), %eax
	movl	-4(%ebp), %ebx
	leave
	.cfi_restore 5
	.cfi_restore 3
	.cfi_def_cfa 4, 4
	ret
	.cfi_endproc
.LFE1:
	.size	read_line, .-read_line
	.globl	clear_screen
	.type	clear_screen, @function
clear_screen:
.LFB2:
	.cfi_startproc
	pushl	%ebp
	.cfi_def_cfa_offset 8
	.cfi_offset 5, -8
	movl	%esp, %ebp
	.cfi_def_cfa_register 5
	pushl	%ebx
	subl	$20, %esp
	.cfi_offset 3, -12
	call	__x86.get_pc_thunk.bx
	addl	$_GLOBAL_OFFSET_TABLE_, %ebx
	movw	$0, -10(%ebp)
	jmp	.L17
.L20:
	movw	$0, -12(%ebp)
	jmp	.L18
.L19:
	movzwl	-12(%ebp), %edx
	movzwl	-10(%ebp), %eax
	subl	$8, %esp
	pushl	%edx
	pushl	%eax
	call	set_marker@PLT
	addl	$16, %esp
	subl	$12, %esp
	pushl	$0
	call	write_char@PLT
	addl	$16, %esp
	movl	-12(%ebp), %eax
	incl	%eax
	movw	%ax, -12(%ebp)
.L18:
	movw	MAX_Y@GOTOFF(%ebx), %ax
	cmpw	%ax, -12(%ebp)
	jb	.L19
	movw	-10(%ebp), %ax
	incl	%eax
	movw	%ax, -10(%ebp)
.L17:
	movw	MAX_X@GOTOFF(%ebx), %ax
	cmpw	%ax, -10(%ebp)
	jb	.L20
	movw	$0, cur_x@GOTOFF(%ebx)
	movw	$0, cur_y@GOTOFF(%ebx)
	movw	cur_y@GOTOFF(%ebx), %ax
	movzwl	%ax, %edx
	movw	cur_x@GOTOFF(%ebx), %ax
	movzwl	%ax, %eax
	subl	$8, %esp
	pushl	%edx
	pushl	%eax
	call	set_marker@PLT
	addl	$16, %esp
	nop
	movl	-4(%ebp), %ebx
	leave
	.cfi_restore 5
	.cfi_restore 3
	.cfi_def_cfa 4, 4
	ret
	.cfi_endproc
.LFE2:
	.size	clear_screen, .-clear_screen
	.globl	write_line
	.type	write_line, @function
write_line:
.LFB3:
	.cfi_startproc
	pushl	%ebp
	.cfi_def_cfa_offset 8
	.cfi_offset 5, -8
	movl	%esp, %ebp
	.cfi_def_cfa_register 5
	pushl	%ebx
	subl	$4, %esp
	.cfi_offset 3, -12
	call	__x86.get_pc_thunk.bx
	addl	$_GLOBAL_OFFSET_TABLE_, %ebx
	jmp	.L22
.L26:
	movl	8(%ebp), %eax
	movb	(%eax), %al
	movsbl	%al, %eax
	cmpl	$10, %eax
	jne	.L23
	movw	cur_y@GOTOFF(%ebx), %ax
	movzwl	%ax, %eax
	leal	1(%eax), %edx
	movw	MAX_Y@GOTOFF(%ebx), %ax
	movzwl	%ax, %ecx
	movl	%edx, %eax
	cltd
	idivl	%ecx
	movl	%edx, %eax
	movw	%ax, cur_y@GOTOFF(%ebx)
	movw	$0, cur_x@GOTOFF(%ebx)
	jmp	.L24
.L23:
	movl	8(%ebp), %eax
	movb	(%eax), %al
	movsbl	%al, %eax
	subl	$12, %esp
	pushl	%eax
	call	write_char@PLT
	addl	$16, %esp
	movw	cur_x@GOTOFF(%ebx), %ax
	movzwl	%ax, %eax
	leal	1(%eax), %edx
	movw	MAX_X@GOTOFF(%ebx), %ax
	movzwl	%ax, %eax
	cmpl	%eax, %edx
	jne	.L25
	movw	cur_y@GOTOFF(%ebx), %ax
	movzwl	%ax, %eax
	leal	1(%eax), %edx
	movw	MAX_Y@GOTOFF(%ebx), %ax
	movzwl	%ax, %ecx
	movl	%edx, %eax
	cltd
	idivl	%ecx
	movl	%edx, %eax
	movw	%ax, cur_y@GOTOFF(%ebx)
.L25:
	movw	cur_x@GOTOFF(%ebx), %ax
	movzwl	%ax, %eax
	leal	1(%eax), %edx
	movw	MAX_X@GOTOFF(%ebx), %ax
	movzwl	%ax, %ecx
	movl	%edx, %eax
	cltd
	idivl	%ecx
	movl	%edx, %eax
	movw	%ax, cur_x@GOTOFF(%ebx)
	nop
.L24:
	incl	8(%ebp)
	movw	cur_y@GOTOFF(%ebx), %ax
	movzwl	%ax, %edx
	movw	cur_x@GOTOFF(%ebx), %ax
	movzwl	%ax, %eax
	subl	$8, %esp
	pushl	%edx
	pushl	%eax
	call	set_marker@PLT
	addl	$16, %esp
.L22:
	movl	8(%ebp), %eax
	movb	(%eax), %al
	testb	%al, %al
	jne	.L26
	nop
	nop
	movl	-4(%ebp), %ebx
	leave
	.cfi_restore 5
	.cfi_restore 3
	.cfi_def_cfa 4, 4
	ret
	.cfi_endproc
.LFE3:
	.size	write_line, .-write_line
	.section	.text.__x86.get_pc_thunk.bx,"axG",@progbits,__x86.get_pc_thunk.bx,comdat
	.globl	__x86.get_pc_thunk.bx
	.hidden	__x86.get_pc_thunk.bx
	.type	__x86.get_pc_thunk.bx, @function
__x86.get_pc_thunk.bx:
.LFB4:
	.cfi_startproc
	movl	(%esp), %ebx
	ret
	.cfi_endproc
.LFE4:
	.ident	"GCC: (Debian 12.2.0-14) 12.2.0"
	.section	.note.GNU-stack,"",@progbits
