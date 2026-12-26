	.text
	.globl	bsum                            # -- Begin function bsum
	.p2align 4
	.type	bsum,@function
bsum:                                   # @bsum
# %bb.0:
	cvttsd2si	%xmm0, %rax
	addq	%rdi, %rax
	addq	8(%rsp), %rax
	addq	16(%rsp), %rax
	addq	24(%rsp), %rax
	addq	32(%rsp), %rax
	ret
.Lfunc_end0:
	.size	bsum, .Lfunc_end0-bsum
                                        # -- End function
