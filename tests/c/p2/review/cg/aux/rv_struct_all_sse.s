	.text
	.globl	vsum4
	.type	vsum4,@function
vsum4:
	subq	$32, %rsp
	movsd	%xmm0, (%rsp)
	movsd	%xmm1, 8(%rsp)
	movss	(%rsp), %xmm0
	cvttss2si %xmm0, %eax
	movss	4(%rsp), %xmm0
	cvttss2si %xmm0, %ecx
	addl	%ecx, %eax
	movss	8(%rsp), %xmm0
	cvttss2si %xmm0, %ecx
	addl	%ecx, %eax
	movss	12(%rsp), %xmm0
	cvttss2si %xmm0, %ecx
	addl	%ecx, %eax
	addq	$32, %rsp
	ret
	.size	vsum4, .-vsum4
