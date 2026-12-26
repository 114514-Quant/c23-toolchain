/* gcc -O0 -S style helpers for xi_dfp_many: nine _Decimal64 arguments —
 * eight in xmm0..xmm7, the ninth on the stack — in both directions. */
	.text
/* _Decimal64 d64_sum9(_Decimal64 x1, ..., _Decimal64 x9): sum via the
 * libc runtime; the ninth argument sits at 8(%rsp) on entry (after the
 * return address). */
	.globl	d64_sum9
	.type	d64_sum9,@function
d64_sum9:
	subq	$88, %rsp
	movsd	%xmm0, (%rsp)
	movsd	%xmm1, 8(%rsp)
	movsd	%xmm2, 16(%rsp)
	movsd	%xmm3, 24(%rsp)
	movsd	%xmm4, 32(%rsp)
	movsd	%xmm5, 40(%rsp)
	movsd	%xmm6, 48(%rsp)
	movsd	%xmm7, 56(%rsp)
	movsd	96(%rsp), %xmm0
	movsd	%xmm0, 64(%rsp)
	movsd	(%rsp), %xmm0
	movq	%xmm0, %rdi
	movsd	8(%rsp), %xmm0
	movq	%xmm0, %rsi
	call	__c23_bid64_add
	movq	%rax, %rdi
	movsd	16(%rsp), %xmm0
	movq	%xmm0, %rsi
	call	__c23_bid64_add
	movq	%rax, %rdi
	movsd	24(%rsp), %xmm0
	movq	%xmm0, %rsi
	call	__c23_bid64_add
	movq	%rax, %rdi
	movsd	32(%rsp), %xmm0
	movq	%xmm0, %rsi
	call	__c23_bid64_add
	movq	%rax, %rdi
	movsd	40(%rsp), %xmm0
	movq	%xmm0, %rsi
	call	__c23_bid64_add
	movq	%rax, %rdi
	movsd	48(%rsp), %xmm0
	movq	%xmm0, %rsi
	call	__c23_bid64_add
	movq	%rax, %rdi
	movsd	56(%rsp), %xmm0
	movq	%xmm0, %rsi
	call	__c23_bid64_add
	movq	%rax, %rdi
	movsd	64(%rsp), %xmm0
	movq	%xmm0, %rsi
	call	__c23_bid64_add
	movq	%rax, %xmm0
	addq	$88, %rsp
	ret
	.size	d64_sum9, .-d64_sum9

/* int run9(void): calls the c23cc callee chk9 with the nine decimal
 * constants 1.0 .. 9.0; the ninth goes on the stack. */
	.globl	run9
	.type	run9,@function
run9:
	subq	$24, %rsp
	movsd	LC1(%rip), %xmm0
	movsd	LC2(%rip), %xmm1
	movsd	LC3(%rip), %xmm2
	movsd	LC4(%rip), %xmm3
	movsd	LC5(%rip), %xmm4
	movsd	LC6(%rip), %xmm5
	movsd	LC7(%rip), %xmm6
	movsd	LC8(%rip), %xmm7
	movq	LC9(%rip), %rax
	movq	%rax, (%rsp)
	call	chk9
	addq	$24, %rsp
	ret
	.size	run9, .-run9

	.section	.rodata
	.align	8
LC1:	.quad	0x31a000000000000a	/* 1.0dd */
LC2:	.quad	0x31a0000000000014
LC3:	.quad	0x31a000000000001e
LC4:	.quad	0x31a0000000000028
LC5:	.quad	0x31a0000000000032
LC6:	.quad	0x31a000000000003c
LC7:	.quad	0x31a0000000000046
LC8:	.quad	0x31a0000000000050
LC9:	.quad	0x31a000000000005a	/* 9.0dd */
	.section	.note.GNU-stack,"",@progbits
