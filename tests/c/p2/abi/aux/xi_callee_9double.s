	.text
	.rodata
	.p2align	3                               # -- Begin function d9
.LCPI0_0:
	.quad	4613937818241073152# double 3
.LCPI0_1:
	.quad	4616189618054758400# double 4
.LCPI0_2:
	.quad	4617315517961601024# double 5
.LCPI0_3:
	.quad	4618441417868443648# double 6
.LCPI0_4:
	.quad	4619567317775286272# double 7
.LCPI0_5:
	.quad	4620693217682128896# double 8
.LCPI0_6:
	.quad	4621256167635550208# double 9
	.text
	.globl	d9
	.p2align 4
	.type	d9,@function
d9:                                     # @d9
# %bb.0:
	movsd	8(%rsp), %xmm8                  # xmm8 = mem[0],zero
	addsd	%xmm1, %xmm1
	addsd	%xmm1, %xmm0
	mulsd	.LCPI0_0(%rip), %xmm2
	addsd	%xmm2, %xmm0
	mulsd	.LCPI0_1(%rip), %xmm3
	addsd	%xmm3, %xmm0
	mulsd	.LCPI0_2(%rip), %xmm4
	mulsd	.LCPI0_3(%rip), %xmm5
	addsd	%xmm4, %xmm0
	addsd	%xmm5, %xmm0
	mulsd	.LCPI0_4(%rip), %xmm6
	addsd	%xmm6, %xmm0
	mulsd	.LCPI0_5(%rip), %xmm7
	addsd	%xmm7, %xmm0
	mulsd	.LCPI0_6(%rip), %xmm8
	addsd	%xmm8, %xmm0
	ret
.Lfunc_end0:
	.size	d9, .Lfunc_end0-d9
                                        # -- End function
