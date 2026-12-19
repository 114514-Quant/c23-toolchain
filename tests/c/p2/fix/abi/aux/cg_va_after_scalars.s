	.section .rodata
	.p2align 3
.LC0:
	.quad	4616189618054758400		# double 4.0
	.text
	.globl	drive
	.type	drive,@function
# real-ABI caller: a=1 in rdi, b=2 in rsi, the int 3 in rdx, the double 4.0 in
# xmm0, then the two eightbytes of the struct in rcx/r8, %al = 1.
drive:
	pushq	%rbp
	movq	%rsp, %rbp
	movl	$1, %edi
	movl	$2, %esi
	movl	$3, %edx
	movsd	.LC0(%rip), %xmm0
	movl	$40, %ecx
	movl	$2, %r8d
	movl	$1, %eax
	call	vread
	leave
	ret
	.size	drive, .-drive
