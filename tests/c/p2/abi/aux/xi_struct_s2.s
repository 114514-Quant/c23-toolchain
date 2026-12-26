	.text
	.globl	s2add                           # -- Begin function s2add
	.p2align 4
	.type	s2add,@function
s2add:                                  # @s2add
# %bb.0:
	addsd	%xmm2, %xmm0
	addsd	%xmm3, %xmm1
	ret
.Lfunc_end0:
	.size	s2add, .Lfunc_end0-s2add
                                        # -- End function
