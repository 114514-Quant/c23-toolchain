	.text
	.file	"xa_w127_neg_rev.c"
	.globl	w127_neg_rev_run                # -- Begin function w127_neg_rev_run
	.p2align	4, 0x90
	.type	w127_neg_rev_run,@function
w127_neg_rev_run:                       # @w127_neg_rev_run
	.cfi_startproc
# %bb.0:
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset %rbp, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register %rbp
	subq	$32, %rsp
	call	neg@PLT
	movq	%rax, -16(%rbp)
	movq	%rdx, -8(%rbp)
	movq	-16(%rbp), %rcx
	movq	-8(%rbp), %rdx
	movabsq	$9223372036854775807, %rax      # imm = 0x7FFFFFFFFFFFFFFF
	xorq	%rax, %rdx
	notq	%rcx
	orq	%rdx, %rcx
	sete	%cl
	movzbl	%cl, %ecx
	movl	%ecx, a(%rip)
	movq	%rax, -24(%rbp)
	movq	$-1, -32(%rbp)
	movq	-32(%rbp), %rdi
	movq	-24(%rbp), %rsi
	call	takes@PLT
	movl	%eax, b
	addq	$32, %rsp
	popq	%rbp
	.cfi_def_cfa %rsp, 8
	ret
.Lfunc_end0:
	.size	w127_neg_rev_run, .Lfunc_end0-w127_neg_rev_run
	.cfi_endproc
                                        # -- End function
	.ident	"clang version 15.0.1 (https://github.com/llvm/llvm-project b73d2c8c720a8c8e6e73b11be4e27afa6cb75bdf)"
	.section	".note.GNU-stack","",@progbits
	.addrsig
	.addrsig_sym neg
	.addrsig_sym takes
	.addrsig_sym a
	.addrsig_sym b
