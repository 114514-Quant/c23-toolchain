/* setjmp.s — setjmp/longjmp for x86-64. lean-c23 W2-LIBC-START.
 *
 * Matches the LOCKED jmp_buf layout contract in include/setjmp.h (8 slots of 8 bytes):
 *   [0] rbx   [1] rsp (post-call stack pointer)   [2] rbp
 *   [3] r12   [4] r13                             [5] r14
 *   [6] r15   [7] rip (return address of the setjmp call)
 *
 * "Post-call stack pointer" is the caller's stack pointer after the call completes
 * (entry rsp + 8), so that after longjmp the caller resumes with the same 16-byte
 * stack alignment a normal return would have produced.
 */
	.text

	.globl	setjmp
	.type	setjmp, @function
setjmp:
	movq	%rbx, 0(%rdi)
	leaq	8(%rsp), %rax
	movq	%rax, 8(%rdi)			/* rsp as the caller sees it after the return */
	movq	%rbp, 16(%rdi)
	movq	%r12, 24(%rdi)
	movq	%r13, 32(%rdi)
	movq	%r14, 40(%rdi)
	movq	%r15, 48(%rdi)
	movq	(%rsp), %rax
	movq	%rax, 56(%rdi)			/* return address */
	xorl	%eax, %eax			/* direct call returns 0 */
	ret
	.size	setjmp, .-setjmp

	.globl	longjmp
	.type	longjmp, @function
longjmp:
	/* rdi = env, esi = val */
	movq	0(%rdi), %rbx
	movq	16(%rdi), %rbp
	movq	24(%rdi), %r12
	movq	32(%rdi), %r13
	movq	40(%rdi), %r14
	movq	48(%rdi), %r15
	movq	8(%rdi), %rsp
	movq	56(%rdi), %rdx			/* return address */
	movl	%esi, %eax
	testl	%eax, %eax
	jnz	1f
	movl	$1, %eax			/* longjmp(env, 0) makes setjmp return 1 */
1:	jmp	*%rdx
	.size	longjmp, .-longjmp

	.section .note.GNU-stack,"",@progbits
