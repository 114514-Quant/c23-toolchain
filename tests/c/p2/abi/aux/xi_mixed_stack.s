	.text
	.rodata
	.p2align	3                               # -- Begin function m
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
.LCPI0_7:
	.quad	4621819117588971520# double 10
	.text
	.globl	m
	.p2align 4
	.type	m,@function
m:                                      # @m
# %bb.0:
	movsd	24(%rsp), %xmm8                 # xmm8 = mem[0],zero
	movsd	16(%rsp), %xmm9                 # xmm9 = mem[0],zero
	movq	8(%rsp), %rax
	leaq	(%rdi,%rsi,2), %rsi
	leaq	(%rdx,%rdx,2), %rdx
	addq	%rsi, %rdx
	leaq	(%rdx,%rcx,4), %rcx
	leaq	(%r8,%r8,4), %rdx
	addq	%rcx, %rdx
	leaq	(%r9,%r9,2), %rcx
	leaq	(%rdx,%rcx,2), %rdx
	leaq	(,%rax,8), %rcx
	subq	%rax, %rcx
	addq	%rdx, %rcx
	addsd	%xmm1, %xmm1
	addsd	%xmm0, %xmm1
	mulsd	.LCPI0_0(%rip), %xmm2
	mulsd	.LCPI0_1(%rip), %xmm3
	addsd	%xmm1, %xmm2
	addsd	%xmm2, %xmm3
	mulsd	.LCPI0_2(%rip), %xmm4
	addsd	%xmm3, %xmm4
	mulsd	.LCPI0_3(%rip), %xmm5
	addsd	%xmm4, %xmm5
	mulsd	.LCPI0_4(%rip), %xmm6
	mulsd	.LCPI0_5(%rip), %xmm7
	addsd	%xmm5, %xmm6
	addsd	%xmm6, %xmm7
	mulsd	.LCPI0_6(%rip), %xmm9
	addsd	%xmm7, %xmm9
	mulsd	.LCPI0_7(%rip), %xmm8
	addsd	%xmm9, %xmm8
	cvttsd2si	%xmm8, %rax
	addq	%rcx, %rax
	ret
.Lfunc_end0:
	.size	m, .Lfunc_end0-m
                                        # -- End function
