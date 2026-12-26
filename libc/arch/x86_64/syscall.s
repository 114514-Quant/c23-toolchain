/* syscall.s — raw Linux x86-64 system calls. lean-c23 W2-LIBC-START.
 *
 * Matches the LOCKED contract libc/src/internal/syscall.h: __syscall0..6 take the
 * system call number as the first C argument followed by up to six arguments and
 * return the raw kernel result (>= 0, or -errno in [-4095, -1]).
 *
 * C arguments: rdi rsi rdx rcx r8 r9
 * Syscall:     rax = number, rdi rsi rdx r10 r8 r9 = arguments; rcx/r11 clobbered.
 */
	.text

	.globl	__syscall0
	.type	__syscall0, @function
__syscall0:
	movq	%rdi, %rax
	syscall
	ret

	.globl	__syscall1
	.type	__syscall1, @function
__syscall1:
	movq	%rdi, %rax
	movq	%rsi, %rdi
	syscall
	ret

	.globl	__syscall2
	.type	__syscall2, @function
__syscall2:
	movq	%rdi, %rax
	movq	%rsi, %rdi
	movq	%rdx, %rsi
	syscall
	ret

	.globl	__syscall3
	.type	__syscall3, @function
__syscall3:
	movq	%rdi, %rax
	movq	%rsi, %rdi
	movq	%rdx, %rsi
	movq	%rcx, %rdx
	syscall
	ret

	.globl	__syscall4
	.type	__syscall4, @function
__syscall4:
	movq	%rdi, %rax
	movq	%rsi, %rdi
	movq	%rdx, %rsi
	movq	%rcx, %rdx
	movq	%r8, %r10
	syscall
	ret

	.globl	__syscall5
	.type	__syscall5, @function
__syscall5:
	movq	%rdi, %rax
	movq	%rsi, %rdi
	movq	%rdx, %rsi
	movq	%rcx, %rdx
	movq	%r8, %r10
	movq	%r9, %r8
	syscall
	ret

	.globl	__syscall6
	.type	__syscall6, @function
__syscall6:
	movq	%rdi, %rax
	movq	%rsi, %rdi
	movq	%rdx, %rsi
	movq	%rcx, %rdx
	movq	%r8, %r10
	movq	%r9, %r8
	movq	8(%rsp), %r9		/* 7th C argument (stack) = 6th syscall argument (phase-2 fix) */
	syscall
	ret

	.section .note.GNU-stack,"",@progbits
