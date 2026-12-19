	.text
	.section .rodata
	.p2align 4
.LC14:
	.long	1092616192			# float 10.0f
	.long	1101004800			# float 20.0f
	.long	1094713344			# float 12.0f
	.long	0					# float 0.0f
	.text
	.globl	drive
	.type	drive,@function
drive:
	pushq	%rbp
	movq	%rsp, %rbp
	movl	$2, %eax
	movl	$1, %edi
	movq	.LC14(%rip), %xmm0
	movq	.LC14+8(%rip), %xmm1
	call	vread4
	movq	%rbp, %rsp
	popq	%rbp
	ret
	.size	drive, .-drive
