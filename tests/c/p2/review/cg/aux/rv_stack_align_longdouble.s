	.text
	.globl	f9l
	.type	f9l,@function
# args 1..6 in rdi..r9, args 7,8,9 at 8(%rsp),16(%rsp),24(%rsp);
# long double (align 16) at 40(%rsp) per the real ABI:
# 40(%rsp) = mantissa 0x8000000000000000, 48(%rsp) = exponent word 0x3FFF.
f9l:
	movq	40(%rsp), %rax
	movabsq	$-9223372036854775808, %rdx
	cmpq	%rdx, %rax
	jne	.Lbad
	movzwl	48(%rsp), %ecx
	cmpl	$16383, %ecx
	jne	.Lbad
	movl	$1, %eax
	ret
.Lbad:
	xorl	%eax, %eax
	ret
	.size	f9l, .-f9l
