	.section .rodata
	.p2align 3
.LC0:
	.quad	4607182488802076160		# double 1.0
	.quad	4611686018427387904		# double 2.0
	.quad	4613937818241073152		# double 3.0
	.quad	4616189618054758400		# double 4.0 (patched below)
	.quad	4617315517961601024		# double 5.0 (patched below)
	.quad	4618441417868443648		# double 6.0 (patched below)
	.p2align 4
.LC1:
	.long	1092616192			# float 10.0f
	.long	1101004800			# float 20.0f
	.long	1094713344			# float 12.0f
	.long	0					# float 0.0f
	.text
	.globl	drive
	.type	drive,@function
# real-ABI caller: n=1 in rdi, d1..d6 in xmm0..xmm5 (fp_offset 48 + 96 = 144),
# the two SSE eightbytes of the struct in xmm6/xmm7 (144 + 32 == 176: the XMM
# file is used up exactly), %al = 8.
drive:
	pushq	%rbp
	movq	%rsp, %rbp
	movl	$8, %eax
	movl	$1, %edi
	movsd	.LC0(%rip), %xmm0
	movsd	.LC0+8(%rip), %xmm1
	movsd	.LC0+16(%rip), %xmm2
	movsd	.LC0+24(%rip), %xmm3
	movsd	.LC0+32(%rip), %xmm4
	movsd	.LC0+40(%rip), %xmm5
	movq	.LC1(%rip), %xmm6
	movq	.LC1+8(%rip), %xmm7
	call	vread
	leave
	ret
	.size	drive, .-drive
