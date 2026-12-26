/* gcc -O0 -S style caller for xi_dfp_caller: materializes decimal constants
 * in .rodata, loads them into XMM registers and calls the c23cc-compiled
 * callees (add32/add64/sub128), then compares against the expected value
 * with the c23cc comparison helpers.  Returns 1 on success. */
	.text
	.globl	run32
	.type	run32,@function
run32:
	subq	$8, %rsp
	movss	LC15(%rip), %xmm0
	movss	LC25(%rip), %xmm1
	call	add32
	movss	LC40(%rip), %xmm1
	call	eq32
	addq	$8, %rsp
	ret
	.size	run32, .-run32

	.globl	run64
	.type	run64,@function
run64:
	subq	$8, %rsp
	movsd	LC15D(%rip), %xmm0
	movsd	LC25D(%rip), %xmm1
	call	add64
	movsd	LC40D(%rip), %xmm1
	call	eq64
	addq	$8, %rsp
	ret
	.size	run64, .-run64

	.globl	run128
	.type	run128,@function
run128:
	subq	$56, %rsp
	movapd	LC25Q(%rip), %xmm0
	movapd	LC05Q(%rip), %xmm1
	call	sub128
	movapd	LC20Q(%rip), %xmm1
	call	eq128
	addq	$56, %rsp
	ret
	.size	run128, .-run128

	.section	.rodata
	.align	4
LC15:	.long	0x3200000f		/* 1.5df */
LC25:	.long	0x32000019		/* 2.5df */
LC40:	.long	0x32000028		/* 4.0df */
	.align	8
LC15D:	.quad	0x31a000000000000f	/* 1.5dd */
LC25D:	.quad	0x31a0000000000019	/* 2.5dd */
LC40D:	.quad	0x31a0000000000028	/* 4.0dd */
	.align	16
LC15Q:	.quad	0xf			/* 1.5dl: lo */
	.quad	0x303e000000000000	/*        hi */
LC25Q:	.quad	0x19			/* 2.5dl */
	.quad	0x303e000000000000
LC20Q:	.quad	0x14		/* 2.0dl */
	.quad	0x303e000000000000
LC05Q:	.quad	0x5		/* 0.5dl */
	.quad	0x303e000000000000
	.section	.note.GNU-stack,"",@progbits
