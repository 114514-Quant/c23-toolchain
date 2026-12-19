	.text
	.globl	f6
	.type	f6,@function
# a1..a6 in rdi..r9; the two eightbytes of the struct are the first stack
# arguments, at 8(%rsp) and 16(%rsp) at function entry.
f6:
	movq	%rdi, %rax
	addq	%rsi, %rax
	addq	%rdx, %rax
	addq	%rcx, %rax
	addq	%r8, %rax
	addq	%r9, %rax
	addq	8(%rsp), %rax
	addq	16(%rsp), %rax
	ret
