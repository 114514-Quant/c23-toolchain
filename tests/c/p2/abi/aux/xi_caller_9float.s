	.text
	.rodata
	.p2align	2                               # -- Begin function run
.LCPI0_0:
	.long	1065353216# float 1
.LCPI0_1:
	.long	1073741824# float 2
.LCPI0_2:
	.long	1077936128# float 3
.LCPI0_3:
	.long	1082130432# float 4
.LCPI0_4:
	.long	1084227584# float 5
.LCPI0_5:
	.long	1086324736# float 6
.LCPI0_6:
	.long	1088421888# float 7
.LCPI0_7:
	.long	1090519040# float 8
.LCPI0_8:
	.long	1091567616# float 9
	.text
	.globl	run
	.p2align 4
	.type	run,@function
run:                                    # @run
# %bb.0:
	pushq	%rbx
	subq	$16, %rsp
	movl	$1091567616, (%rsp)             # imm = 0x41100000
	movss	.LCPI0_0(%rip), %xmm0           # xmm0 = mem[0],zero,zero,zero
	movss	.LCPI0_1(%rip), %xmm1           # xmm1 = mem[0],zero,zero,zero
	movss	.LCPI0_2(%rip), %xmm2           # xmm2 = mem[0],zero,zero,zero
	movss	.LCPI0_3(%rip), %xmm3           # xmm3 = mem[0],zero,zero,zero
	movss	.LCPI0_4(%rip), %xmm4           # xmm4 = mem[0],zero,zero,zero
	movss	.LCPI0_5(%rip), %xmm5           # xmm5 = mem[0],zero,zero,zero
	movss	.LCPI0_6(%rip), %xmm6           # xmm6 = mem[0],zero,zero,zero
	movss	.LCPI0_7(%rip), %xmm7           # xmm7 = mem[0],zero,zero,zero
	call	f9
	cvttss2si	%xmm0, %rbx
	movl	$1065353216, (%rsp)             # imm = 0x3F800000
	movss	.LCPI0_8(%rip), %xmm0           # xmm0 = mem[0],zero,zero,zero
	movss	.LCPI0_7(%rip), %xmm1           # xmm1 = mem[0],zero,zero,zero
	movss	.LCPI0_6(%rip), %xmm2           # xmm2 = mem[0],zero,zero,zero
	movss	.LCPI0_5(%rip), %xmm3           # xmm3 = mem[0],zero,zero,zero
	movss	.LCPI0_4(%rip), %xmm4           # xmm4 = mem[0],zero,zero,zero
	movss	.LCPI0_3(%rip), %xmm5           # xmm5 = mem[0],zero,zero,zero
	movss	.LCPI0_2(%rip), %xmm6           # xmm6 = mem[0],zero,zero,zero
	movss	.LCPI0_1(%rip), %xmm7           # xmm7 = mem[0],zero,zero,zero
	call	f9
	cvttss2si	%xmm0, %rax
	imulq	$1000, %rax, %rax               # imm = 0x3E8
	addq	%rbx, %rax
	addq	$16, %rsp
	popq	%rbx
	ret
.Lfunc_end0:
	.size	run, .Lfunc_end0-run
                                        # -- End function
