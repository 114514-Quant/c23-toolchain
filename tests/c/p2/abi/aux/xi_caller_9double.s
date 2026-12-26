	.text
	.rodata
	.p2align	3                               # -- Begin function run
.LCPI0_0:
	.quad	4607182418800017408# double 1
.LCPI0_1:
	.quad	4611686018427387904# double 2
.LCPI0_2:
	.quad	4613937818241073152# double 3
.LCPI0_3:
	.quad	4616189618054758400# double 4
.LCPI0_4:
	.quad	4617315517961601024# double 5
.LCPI0_5:
	.quad	4618441417868443648# double 6
.LCPI0_6:
	.quad	4619567317775286272# double 7
.LCPI0_7:
	.quad	4620693217682128896# double 8
.LCPI0_8:
	.quad	4621256167635550208# double 9
	.text
	.globl	run
	.p2align 4
	.type	run,@function
run:                                    # @run
# %bb.0:
	pushq	%rbx
	subq	$16, %rsp
	movabsq	$4621256167635550208, %rax      # imm = 0x4022000000000000
	movq	%rax, (%rsp)
	movsd	.LCPI0_0(%rip), %xmm0           # xmm0 = mem[0],zero
	movsd	.LCPI0_1(%rip), %xmm1           # xmm1 = mem[0],zero
	movsd	.LCPI0_2(%rip), %xmm2           # xmm2 = mem[0],zero
	movsd	.LCPI0_3(%rip), %xmm3           # xmm3 = mem[0],zero
	movsd	.LCPI0_4(%rip), %xmm4           # xmm4 = mem[0],zero
	movsd	.LCPI0_5(%rip), %xmm5           # xmm5 = mem[0],zero
	movsd	.LCPI0_6(%rip), %xmm6           # xmm6 = mem[0],zero
	movsd	.LCPI0_7(%rip), %xmm7           # xmm7 = mem[0],zero
	call	d9
	cvttsd2si	%xmm0, %rbx
	movabsq	$4607182418800017408, %rax      # imm = 0x3FF0000000000000
	movq	%rax, (%rsp)
	movsd	.LCPI0_8(%rip), %xmm0           # xmm0 = mem[0],zero
	movsd	.LCPI0_7(%rip), %xmm1           # xmm1 = mem[0],zero
	movsd	.LCPI0_6(%rip), %xmm2           # xmm2 = mem[0],zero
	movsd	.LCPI0_5(%rip), %xmm3           # xmm3 = mem[0],zero
	movsd	.LCPI0_4(%rip), %xmm4           # xmm4 = mem[0],zero
	movsd	.LCPI0_3(%rip), %xmm5           # xmm5 = mem[0],zero
	movsd	.LCPI0_2(%rip), %xmm6           # xmm6 = mem[0],zero
	movsd	.LCPI0_1(%rip), %xmm7           # xmm7 = mem[0],zero
	call	d9
	cvttsd2si	%xmm0, %rax
	imulq	$1000, %rax, %rax               # imm = 0x3E8
	addq	%rbx, %rax
	addq	$16, %rsp
	popq	%rbx
	ret
.Lfunc_end0:
	.size	run, .Lfunc_end0-run
                                        # -- End function
