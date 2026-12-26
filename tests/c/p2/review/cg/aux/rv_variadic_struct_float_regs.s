	.text
	.globl	vsum
	.type	vsum,@function
vsum:
	cvttsd2si %xmm0, %eax
	addl	%esi, %eax
	ret
	.size	vsum, .-vsum
