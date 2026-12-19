	.text
	.globl	vmix
	.type	vmix,@function
vmix:
	movq	%rdi, %rax
	imulq	$1000, %rax
	movq	%rsi, %r10
	imulq	$100, %r10
	addq	%r10, %rax
	movq	%rdx, %r10
	imulq	$10, %r10
	addq	%r10, %rax
	addq	%rcx, %rax
	cvttsd2si %xmm0, %r10
	addq	%r10, %rax
	ret
