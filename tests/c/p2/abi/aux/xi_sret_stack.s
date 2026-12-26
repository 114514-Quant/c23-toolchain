	.text
	.globl	combo                           # -- Begin function combo
	.p2align 4
	.type	combo,@function
combo:                                  # @combo
# %bb.0:
	movq	%rdi, %rax
	movq	16(%rsp), %r10
	addsd	%xmm1, %xmm0
	cvttsd2si	%xmm0, %rdi
	movq	%rdi, (%rax)
	movq	%r10, 8(%rax)
	addsd	%xmm3, %xmm2
	cvttsd2si	%xmm2, %rdi
	movq	%rdi, 16(%rax)
	addq	%rdx, %rsi
	addq	%rcx, %rsi
	addq	%r8, %rsi
	addq	%r9, %rsi
	addq	8(%rsp), %rsi
	movq	%rsi, 24(%rax)
	ret
.Lfunc_end0:
	.size	combo, .Lfunc_end0-combo
                                        # -- End function
