	.text
	.globl	vsum
	.type	vsum,@function
vsum:
	movl	%esi, %eax
	addl	%edx, %eax
	ret
	.size	vsum, .-vsum
