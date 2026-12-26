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
	jnz	.Llongjmp_nonzero
	movl	$1, %eax			/* longjmp(env, 0) makes setjmp return 1 */
.Llongjmp_nonzero:
	jmp	*%rdx
	.size	longjmp, .-longjmp


	.globl	__sigsetjmp
	.type	__sigsetjmp, @function
__sigsetjmp:
	/* rdi = env, esi = savemask.  Slots 0-7 exactly like setjmp above. */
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
	xorl	%eax, %eax
	testl	%esi, %esi
	setne	%al				/* __mask_was_saved = (savemask != 0) */
	movq	%rax, 64(%rdi)
	leaq	72(%rdi), %rdx			/* oldset = &env->__saved_mask */
	je	.Lsigsetjmp_nomask		/* savemask == 0: no mask capture */
	/* rt_sigprocmask(SIG_BLOCK, NULL, &env->__saved_mask, 8); the kernel keeps
	 * rdi/rsi/rdx/r10 and all callee-saved registers, clobbers rax/rcx/r11. */
	xorl	%edi, %edi			/* how = SIG_BLOCK */
	xorl	%esi, %esi			/* set = NULL */
	movl	$8, %r10d			/* sigsetsize */
	movl	$14, %eax			/* SYS_rt_sigprocmask */
	syscall
.Lsigsetjmp_nomask:
	xorl	%eax, %eax			/* direct call returns 0 */
	ret
	.size	__sigsetjmp, .-__sigsetjmp

	.globl	siglongjmp
	.type	siglongjmp, @function
siglongjmp:
	/* rdi = env, esi = val.  Never returns, so callee-saved registers are free. */
	movq	%rdi, %rbx			/* env pointer; rbx is reloaded from env below */
	movl	%esi, %r8d			/* val; r8/r9 survive the syscall */
	movq	64(%rbx), %rax			/* __mask_was_saved */
	testq	%rax, %rax
	je	.Lsiglongjmp_nomask
	/* rt_sigprocmask(SIG_SETMASK, &env->__saved_mask, NULL, 8) */
	movl	$2, %edi			/* how = SIG_SETMASK */
	leaq	72(%rbx), %rsi			/* set = &env->__saved_mask */
	xorl	%edx, %edx			/* oldset = NULL */
	movl	$14, %eax			/* SYS_rt_sigprocmask */
	movl	$8, %r10d			/* sigsetsize */
	syscall
.Lsiglongjmp_nomask:
	movq	16(%rbx), %rbp
	movq	24(%rbx), %r12
	movq	32(%rbx), %r13
	movq	40(%rbx), %r14
	movq	48(%rbx), %r15
	movq	8(%rbx), %rsp
	movq	56(%rbx), %rdx			/* return address */
	movq	0(%rbx), %rbx			/* rbx last: env pointer until now */
	movl	%r8d, %eax
	testl	%eax, %eax
	jnz	.Lsiglongjmp_nonzero
	movl	$1, %eax			/* siglongjmp(env, 0) makes sigsetjmp return 1 */
.Lsiglongjmp_nonzero:
	jmp	*%rdx
	.size	siglongjmp, .-siglongjmp

	.globl	_setjmp
	.type	_setjmp, @function
_setjmp:
	jmp	setjmp				/* identical: this setjmp never saves a mask */
	.size	_setjmp, .-_setjmp

	.globl	_longjmp
	.type	_longjmp, @function
_longjmp:
	jmp	longjmp
	.size	_longjmp, .-_longjmp

	.section .note.GNU-stack,"",@progbits
