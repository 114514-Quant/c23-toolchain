	.text
	.globl	vmix
	.type	vmix,@function
vmix:
	cvttsd2si %xmm0, %eax
	imulq	$100, %rax, %rax
	imulq	$10, %rdx, %rdx
	addq	%rsi, %rdx
	addq	%rdx, %rax
	imulq	$1000, %rcx, %rcx
	addq	%rcx, %rax
	ret
	.size	vmix, .-vmix
