	.section .rodata
	.p2align 4
.LC0:
	.long	1092616192			# float 10.0f
	.long	1101004800			# float 20.0f
	.long	1094713344			# float 12.0f
	.long	0					# float 0.0f
	.text
	.globl	drive
	.type	drive,@function
# real-ABI caller: n=1 in rdi, the two SSE eightbytes of the struct in
# xmm0/xmm1, %al = 2.
drive:
	pushq	%rbp
	movq	%rsp, %rbp
	movl	$1, %edi
	movq	.LC0(%rip), %xmm0
	movq	.LC0+8(%rip), %xmm1
	movl	$2, %eax
	call	vread
	leave
	ret
	.size	drive, .-drive
