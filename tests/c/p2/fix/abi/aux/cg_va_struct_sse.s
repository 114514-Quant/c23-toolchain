	.section .rodata
	.p2align 3
.LC0:
	.quad	4622945017495814144		# double 12.0
	.text
	.globl	drive
	.type	drive,@function
# real-ABI caller: n=1 in rdi, the INTEGER eightbyte of the struct in rsi,
# its SSE eightbyte in xmm0, %al = 1.
drive:
	pushq	%rbp
	movq	%rsp, %rbp
	movl	$1, %edi
	movl	$30, %esi
	movsd	.LC0(%rip), %xmm0
	movl	$1, %eax
	call	vread
	leave
	ret
	.size	drive, .-drive
