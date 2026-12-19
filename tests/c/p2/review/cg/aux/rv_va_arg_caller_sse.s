	.text
	.section .rodata
	.p2align 3
.LC12:
	.quad	4622945017495814144		# double 12.0
	.text
	.globl	drive
	.type	drive,@function
drive:
	pushq	%rbp
	movq	%rsp, %rbp
	movl	$1, %eax
	movl	$1, %edi
	movl	$30, %esi
	movsd	.LC12(%rip), %xmm0
	call	vread2
	leave
	ret
	.size	drive, .-drive
