	.text
	.globl	drive
	.type	drive,@function
# real-ABI caller: n=1 in rdi, the two eightbytes of the struct in rsi/rdx,
# %al = 1 (no vector registers used).
drive:
	pushq	%rbp
	movq	%rsp, %rbp
	movl	$1, %edi
	movl	$40, %esi
	movl	$2, %edx
	movl	$1, %eax
	call	vread
	leave
	ret
	.size	drive, .-drive
