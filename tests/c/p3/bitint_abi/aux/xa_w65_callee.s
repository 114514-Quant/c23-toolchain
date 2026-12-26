	.text
	.file	"xa_w65_callee.c"
	.globl	add65                           # -- Begin function add65
	.p2align	4, 0x90
	.type	add65,@function
add65:                                  # @add65
	.cfi_startproc
# %bb.0:
	movq	%rdx, %rax
	movq	%rdi, -32(%rsp)
	movq	%rsi, -24(%rsp)
	movl	-24(%rsp), %edx
	movq	%rax, -48(%rsp)
	movq	%rcx, -40(%rsp)
	movl	-40(%rsp), %ecx
	addq	%rdi, %rax
	adcq	%rdx, %rcx
	andl	$1, %ecx
	movb	%cl, -8(%rsp)
	movq	%rax, -16(%rsp)
	movq	-8(%rsp), %rdx
	ret
.Lfunc_end0:
	.size	add65, .Lfunc_end0-add65
	.cfi_endproc
                                        # -- End function
	.globl	mul65                           # -- Begin function mul65
	.p2align	4, 0x90
	.type	mul65,@function
mul65:                                  # @mul65
	.cfi_startproc
# %bb.0:
	movq	%rdx, %r8
	movq	%rdi, -32(%rsp)
	movq	%rsi, -24(%rsp)
	movq	%rdx, -48(%rsp)
	movq	%rcx, -40(%rsp)
	movq	%rdx, %rax
	mulq	%rdi
	imull	-24(%rsp), %r8d
	addl	%edx, %r8d
	imull	-40(%rsp), %edi
	addl	%r8d, %edi
	andl	$1, %edi
	movb	%dil, -8(%rsp)
	movq	%rax, -16(%rsp)
	movq	-8(%rsp), %rdx
	ret
.Lfunc_end1:
	.size	mul65, .Lfunc_end1-mul65
	.cfi_endproc
                                        # -- End function
	.globl	neg65                           # -- Begin function neg65
	.p2align	4, 0x90
	.type	neg65,@function
neg65:                                  # @neg65
	.cfi_startproc
# %bb.0:
	movq	%rdi, %rax
	movq	%rdi, -32(%rsp)
	movq	%rsi, -24(%rsp)
	movl	-24(%rsp), %ecx
	xorl	%edx, %edx
	neg	%rax
	sbbq	%rcx, %rdx
	andl	$1, %edx
	movb	%dl, -8(%rsp)
	movq	%rax, -16(%rsp)
	movq	-8(%rsp), %rdx
	ret
.Lfunc_end2:
	.size	neg65, .Lfunc_end2-neg65
	.cfi_endproc
                                        # -- End function
	.globl	mix65                           # -- Begin function mix65
	.p2align	4, 0x90
	.type	mix65,@function
mix65:                                  # @mix65
	.cfi_startproc
# %bb.0:
	movq	%rdi, %rax
	movq	%rdi, -32(%rsp)
	movq	%rsi, -24(%rsp)
	movl	-24(%rsp), %ecx
	movslq	%edx, %rdx
	movq	%rdx, %rsi
	sarq	$63, %rsi
	subq	%rdx, %rax
	sbbq	%rsi, %rcx
	andl	$1, %ecx
	movb	%cl, -8(%rsp)
	movq	%rax, -16(%rsp)
	movq	-8(%rsp), %rdx
	ret
.Lfunc_end3:
	.size	mix65, .Lfunc_end3-mix65
	.cfi_endproc
                                        # -- End function
	.ident	"clang version 15.0.1 (https://github.com/llvm/llvm-project b73d2c8c720a8c8e6e73b11be4e27afa6cb75bdf)"
	.section	".note.GNU-stack","",@progbits
	.addrsig
