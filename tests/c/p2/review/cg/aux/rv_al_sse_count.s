	.text
	.globl	val
	.type	val,@function
val:
	movzbl	%al, %eax
	ret
	.size	val, .-val
