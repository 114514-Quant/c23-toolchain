/* gcc -O0 -S style helpers for xi_varargs: decimal floating values in the
 * variable argument list — _Decimal64 varargs arrive in xmm0..xmm2 (SSE
 * register numbering is independent of the named `int n` in rdi). */
	.text
/* _Decimal64 vsum(int n, ...): sums the three _Decimal64 varargs. */
	.globl	vsum
	.type	vsum,@function
vsum:
	subq	$24, %rsp
	movq	%xmm0, %rdi
	movq	%xmm1, %rsi
	movq	%xmm2, %rax
	movq	%rax, (%rsp)
	call	__c23_bid64_add
	movq	%rax, %rdi
	movq	(%rsp), %rsi
	call	__c23_bid64_add
	movq	%rax, %xmm0
	addq	$24, %rsp
	ret
	.size	vsum, .-vsum

/* long vtake_run(void): calls the c23cc varargs callee vtake(3, 1.0dd,
 * 2.0dd, 3.0dd) and returns the integer result. */
	.globl	vtake_run
	.type	vtake_run,@function
vtake_run:
	subq	$8, %rsp
	movl	$3, %edi
	movsd	LCV1(%rip), %xmm0
	movsd	LCV2(%rip), %xmm1
	movsd	LCV3(%rip), %xmm2
	movl	$3, %eax
	call	vtake
	addq	$8, %rsp
	ret
	.size	vtake_run, .-vtake_run

	.section	.rodata
	.align	8
LCV1:	.quad	0x31a000000000000a	/* 1.0dd */
LCV2:	.quad	0x31a0000000000014	/* 2.0dd */
LCV3:	.quad	0x31a000000000001e	/* 3.0dd */
	.section	.note.GNU-stack,"",@progbits
