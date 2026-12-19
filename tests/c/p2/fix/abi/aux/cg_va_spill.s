	.text
	.globl	drive
	.type	drive,@function
# real-ABI caller: a1..a6 in rdi..r9 use up the GP file, so the two eightbytes
# of the struct are stack arguments: push s.b first, then s.a, so that s.a is
# at the lower address (8(%rsp) at callee entry). %al = 0.
drive:
	pushq	%rbp
	movq	%rsp, %rbp
	subq	$16, %rsp
	movq	$8, 8(%rsp)
	movq	$7, 0(%rsp)
	movl	$1, %edi
	movl	$2, %esi
	movl	$3, %edx
	movl	$4, %ecx
	movl	$5, %r8d
	movl	$6, %r9d
	xorl	%eax, %eax
	call	vread
	leave
	ret
	.size	drive, .-drive
