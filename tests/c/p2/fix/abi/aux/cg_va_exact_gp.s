	.text
	.globl	drive
	.type	drive,@function
# real-ABI caller: a1..a4 in rdi..rcx, the two eightbytes of the struct in
# r8/r9 (gp_offset 32 + 16 == 48: the GP file is used up exactly), %al = 1.
drive:
	pushq	%rbp
	movq	%rsp, %rbp
	movl	$1, %edi
	movl	$2, %esi
	movl	$3, %edx
	movl	$4, %ecx
	movl	$5, %r8d
	movl	$6, %r9d
	movl	$1, %eax
	call	vread
	leave
	ret
	.size	drive, .-drive
