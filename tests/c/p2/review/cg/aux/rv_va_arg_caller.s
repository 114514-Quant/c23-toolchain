	.text
	.globl	drive
	.type	drive,@function
drive:
	pushq	%rbp
	movq	%rsp, %rbp
	xorl	%eax, %eax
	movl	$1, %edi
	movl	$42, %esi
	movl	$7, %edx
	call	vread
	leave
	ret
	.size	drive, .-drive
