	.text
	.globl	vsum                            # -- Begin function vsum
	.p2align 4
	.type	vsum,@function
vsum:                                   # @vsum
# %bb.0:
	subq	$88, %rsp
	movq	%rsi, -88(%rsp)
	movq	%rdx, -80(%rsp)
	movq	%rcx, -72(%rsp)
	movq	%r8, -64(%rsp)
	movq	%r9, -56(%rsp)
	testb	%al, %al
	je	.LBB0_14
# %bb.13:
	movaps	%xmm0, -48(%rsp)
	movaps	%xmm1, -32(%rsp)
	movaps	%xmm2, -16(%rsp)
	movaps	%xmm3, (%rsp)
	movaps	%xmm4, 16(%rsp)
	movaps	%xmm5, 32(%rsp)
	movaps	%xmm6, 48(%rsp)
	movaps	%xmm7, 64(%rsp)
.LBB0_14:
	leaq	-96(%rsp), %rax
	movq	%rax, -112(%rsp)
	leaq	96(%rsp), %rax
	movq	%rax, -120(%rsp)
	movabsq	$206158430216, %rax             # imm = 0x3000000008
	movq	%rax, -128(%rsp)
	xorl	%ecx, %ecx
	testl	%edi, %edi
	jle	.LBB0_1
# %bb.2:
	movq	-112(%rsp), %r8
	xorl	%eax, %eax
	jmp	.LBB0_3
	.p2align 4
.LBB0_9:                                #   in Loop: Header=BB0_3 Depth=1
	movq	-120(%rsp), %rsi
	leaq	8(%rsi), %rdx
	movq	%rdx, -120(%rsp)
.LBB0_10:                               #   in Loop: Header=BB0_3 Depth=1
	movslq	(%rsi), %rsi
.LBB0_11:                               #   in Loop: Header=BB0_3 Depth=1
	addq	%rsi, %rax
	incl	%ecx
	cmpl	%ecx, %edi
	je	.LBB0_12
.LBB0_3:                                # =>This Inner Loop Header: Depth=1
	testb	$1, %cl
	jne	.LBB0_4
# %bb.7:                                #   in Loop: Header=BB0_3 Depth=1
	movslq	-128(%rsp), %rdx
	cmpq	$40, %rdx
	ja	.LBB0_9
# %bb.8:                                #   in Loop: Header=BB0_3 Depth=1
	movq	%rdx, %rsi
	addq	%r8, %rsi
	addl	$8, %edx
	movl	%edx, -128(%rsp)
	jmp	.LBB0_10
	.p2align 4
.LBB0_4:                                #   in Loop: Header=BB0_3 Depth=1
	movslq	-124(%rsp), %rsi
	cmpq	$160, %rsi
	ja	.LBB0_6
# %bb.5:                                #   in Loop: Header=BB0_3 Depth=1
	movq	%rsi, %rdx
	addq	%r8, %rdx
	addl	$16, %esi
	movl	%esi, -124(%rsp)
	cvttsd2si	(%rdx), %rsi
	jmp	.LBB0_11
	.p2align 4
.LBB0_6:                                #   in Loop: Header=BB0_3 Depth=1
	movq	-120(%rsp), %rdx
	leaq	8(%rdx), %rsi
	movq	%rsi, -120(%rsp)
	cvttsd2si	(%rdx), %rsi
	jmp	.LBB0_11
.LBB0_12:
	addq	$88, %rsp
	ret
.LBB0_1:
	xorl	%eax, %eax
	addq	$88, %rsp
	ret
.Lfunc_end0:
	.size	vsum, .Lfunc_end0-vsum
                                        # -- End function
	.globl	vall                            # -- Begin function vall
	.p2align 4
	.type	vall,@function
vall:                                   # @vall
# %bb.0:
	subq	$88, %rsp
	movq	%rsi, -88(%rsp)
	movq	%rdx, -80(%rsp)
	movq	%rcx, -72(%rsp)
	movq	%r8, -64(%rsp)
	movq	%r9, -56(%rsp)
	testb	%al, %al
	je	.LBB1_9
# %bb.8:
	movaps	%xmm0, -48(%rsp)
	movaps	%xmm1, -32(%rsp)
	movaps	%xmm2, -16(%rsp)
	movaps	%xmm3, (%rsp)
	movaps	%xmm4, 16(%rsp)
	movaps	%xmm5, 32(%rsp)
	movaps	%xmm6, 48(%rsp)
	movaps	%xmm7, 64(%rsp)
.LBB1_9:
	leaq	-96(%rsp), %rax
	movq	%rax, -112(%rsp)
	leaq	96(%rsp), %rax
	movq	%rax, -120(%rsp)
	movabsq	$206158430216, %rax             # imm = 0x3000000008
	movq	%rax, -128(%rsp)
	testl	%edi, %edi
	jle	.LBB1_1
# %bb.2:
	movq	-112(%rsp), %rcx
	xorl	%eax, %eax
	jmp	.LBB1_3
	.p2align 4
.LBB1_5:                                #   in Loop: Header=BB1_3 Depth=1
	movq	-120(%rsp), %rdx
	leaq	8(%rdx), %rsi
	movq	%rsi, -120(%rsp)
.LBB1_6:                                #   in Loop: Header=BB1_3 Depth=1
	cvttsd2si	(%rdx), %rdx
	addq	%rdx, %rax
	decl	%edi
	je	.LBB1_7
.LBB1_3:                                # =>This Inner Loop Header: Depth=1
	movslq	-124(%rsp), %rsi
	cmpq	$160, %rsi
	ja	.LBB1_5
# %bb.4:                                #   in Loop: Header=BB1_3 Depth=1
	movq	%rsi, %rdx
	addq	%rcx, %rdx
	addl	$16, %esi
	movl	%esi, -124(%rsp)
	jmp	.LBB1_6
.LBB1_7:
	addq	$88, %rsp
	ret
.LBB1_1:
	xorl	%eax, %eax
	addq	$88, %rsp
	ret
.Lfunc_end1:
	.size	vall, .Lfunc_end1-vall
                                        # -- End function
