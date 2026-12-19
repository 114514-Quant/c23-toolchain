	.text
	.globl	vsum
	.type	vsum,@function
vsum:
	movl	%esi, %eax
	cvttsd2si %xmm0, %edx
	addl	%edx, %eax
	ret
