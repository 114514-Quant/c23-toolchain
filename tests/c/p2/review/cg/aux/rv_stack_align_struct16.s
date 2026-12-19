	.text
	.globl	f9a
	.type	f9a,@function
# args 1..6 in rdi..r9, args 7,8,9 at 8(%rsp),16(%rsp),24(%rsp);
# struct A16 (align 16) at 40(%rsp) per the real ABI.
f9a:
	movq	40(%rsp), %rax
	ret
	.size	f9a, .-f9a
