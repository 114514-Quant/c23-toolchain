	.text
	.globl	m1                              # -- Begin function m1
	.p2align 4
	.type	m1,@function
m1:                                     # @m1
# %bb.0:
	cvtsi2sd	%edi, %xmm1
	addsd	%xmm1, %xmm0
	ret
.Lfunc_end0:
	.size	m1, .Lfunc_end0-m1
                                        # -- End function
	.globl	dm                              # -- Begin function dm
	.p2align 4
	.type	dm,@function
dm:                                     # @dm
# %bb.0:
	cvtsi2sd	%edi, %xmm1
	addsd	%xmm1, %xmm0
	ret
.Lfunc_end1:
	.size	dm, .Lfunc_end1-dm
                                        # -- End function
	.globl	m1scale                         # -- Begin function m1scale
	.p2align 4
	.type	m1scale,@function
m1scale:                                # @m1scale
# %bb.0:
	movl	%edi, %eax
	cvtsi2sd	%esi, %xmm1
	imull	%esi, %eax
	mulsd	%xmm1, %xmm0
	ret
.Lfunc_end2:
	.size	m1scale, .Lfunc_end2-m1scale
                                        # -- End function
