	.text
	.globl	bmake                           # -- Begin function bmake
	.p2align 4
	.type	bmake,@function
bmake:                                  # @bmake
# %bb.0:
	movq	%rdi, %rax
	movq	%rsi, (%rdi)
	movq	%rdx, 8(%rdi)
	cvttsd2si	%xmm0, %rdi
	movq	%rdi, 16(%rax)
	addq	%rsi, %rdx
	addq	%rcx, %rdx
	addq	%r8, %rdx
	movq	%rdx, 24(%rax)
	ret
.Lfunc_end0:
	.size	bmake, .Lfunc_end0-bmake
                                        # -- End function
