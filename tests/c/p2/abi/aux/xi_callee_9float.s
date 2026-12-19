	.text
	.rodata
	.p2align	2                               # -- Begin function f9
.LCPI0_0:
	.long	1077936128# float 3
.LCPI0_1:
	.long	1082130432# float 4
.LCPI0_2:
	.long	1084227584# float 5
.LCPI0_3:
	.long	1086324736# float 6
.LCPI0_4:
	.long	1088421888# float 7
.LCPI0_5:
	.long	1090519040# float 8
.LCPI0_6:
	.long	1091567616# float 9
	.text
	.globl	f9
	.p2align 4
	.type	f9,@function
f9:                                     # @f9
# %bb.0:
	movss	8(%rsp), %xmm8                  # xmm8 = mem[0],zero,zero,zero
	addss	%xmm1, %xmm1
	addss	%xmm1, %xmm0
	mulss	.LCPI0_0(%rip), %xmm2
	addss	%xmm2, %xmm0
	mulss	.LCPI0_1(%rip), %xmm3
	addss	%xmm3, %xmm0
	mulss	.LCPI0_2(%rip), %xmm4
	mulss	.LCPI0_3(%rip), %xmm5
	addss	%xmm4, %xmm0
	addss	%xmm5, %xmm0
	mulss	.LCPI0_4(%rip), %xmm6
	addss	%xmm6, %xmm0
	mulss	.LCPI0_5(%rip), %xmm7
	addss	%xmm7, %xmm0
	mulss	.LCPI0_6(%rip), %xmm8
	addss	%xmm8, %xmm0
	ret
.Lfunc_end0:
	.size	f9, .Lfunc_end0-f9
                                        # -- End function
