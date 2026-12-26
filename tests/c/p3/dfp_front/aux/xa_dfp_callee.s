/* gcc -O0 -S style callee for xi_dfp_callee: decimal arguments arrive in
 * XMM registers per the x86-64 psABI (_Decimal32 in the low 4 bytes,
 * _Decimal64 in the low 8, _Decimal128 as one whole 16-byte unit), and the
 * result goes back in xmm0.  The arithmetic itself is delegated to the
 * libc __c23_bid* runtime, whose container types are uint32/uint64. */
	.text
	.globl	d32_add
	.type	d32_add,@function
d32_add:
	subq	$8, %rsp
	movd	%xmm0, %edi
	movd	%xmm1, %esi
	call	__c23_bid32_add
	movd	%eax, %xmm0
	addq	$8, %rsp
	ret
	.size	d32_add, .-d32_add

	.globl	d64_add
	.type	d64_add,@function
d64_add:
	subq	$8, %rsp
	movq	%xmm0, %rdi
	movq	%xmm1, %rsi
	call	__c23_bid64_add
	movq	%rax, %xmm0
	addq	$8, %rsp
	ret
	.size	d64_add, .-d64_add

	.globl	d128_sub
	.type	d128_sub,@function
d128_sub:
	subq	$56, %rsp
	movapd	%xmm0, (%rsp)
	movapd	%xmm1, 16(%rsp)
	leaq	32(%rsp), %rdi
	movq	%rsp, %rsi
	leaq	16(%rsp), %rdx
	call	__c23_bid128_sub
	movapd	32(%rsp), %xmm0
	addq	$56, %rsp
	ret
	.size	d128_sub, .-d128_sub

	.section	.note.GNU-stack,"",@progbits
