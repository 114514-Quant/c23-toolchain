/* clone.s — thread creation and self-teardown (phase 2, PH2-PTHREAD-CORE).
 *
 * long __clone(fn, arg, stack_top, flags, ptid, tls, ctid)
 *   rdi=fn rsi=arg rdx=stack_top rcx=flags r8=ptid r9=tls [rsp+8]=ctid
 *
 * Calls SYS_clone (56) with the CLONE_* flag set from pthread_create.c and
 * returns the kernel tid in the parent; the child runs fn(arg) on the new
 * stack and exits through pthread_exit (which never returns).
 */
	.text

	.globl	__clone
	.type	__clone, @function
__clone:
	pushq	%rbx
	pushq	%r12
	pushq	%r13
	pushq	%r14
	/* ctid is now at 40(%rsp) */
	movq	%rdi, %r12			/* fn */
	movq	%rsi, %r13			/* arg */
	movq	%rcx, %r14			/* flags */
	andq	$-16, %rdx			/* child stack top, 16-byte aligned */
	movq	%rdx, %rsi			/* syscall arg2: stack */
	movq	%r14, %rdi			/* syscall arg1: flags */
	movq	%r8, %rdx			/* syscall arg3: parent tidptr */
	movq	40(%rsp), %r10			/* syscall arg4: child tidptr */
	movq	%r9, %r8			/* syscall arg5: tls */
	movl	$56, %eax			/* SYS_clone */
	syscall
	testl	%eax, %eax
	jnz	1f
	/* child: registers are the parent's at syscall entry, so r12 = fn,
	 * r13 = arg. Run the start routine and exit through pthread_exit. */
	xorl	%ebp, %ebp
	movq	%r13, %rdi
	call	*%r12
	movq	%rax, %rdi
	call	pthread_exit
	hlt
1:
	popq	%r14
	popq	%r13
	popq	%r12
	popq	%rbx
	ret
	.size	__clone, .-__clone

	.globl	__c23_unmapself
	.type	__c23_unmapself, @function
	/* __c23_unmapself(map, size): munmap then SYS_exit(0); register-only
	 * after the munmap, so the (unmapped) stack is never touched again. */
__c23_unmapself:
	movl	$11, %eax			/* SYS_munmap */
	syscall
	movl	$60, %eax			/* SYS_exit */
	xorl	%edi, %edi
	syscall
	jmp	__c23_unmapself			/* unreachable */
	.size	__c23_unmapself, .-__c23_unmapself

	.globl	__c23_die_joinable
	.type	__c23_die_joinable, @function
	/* __c23_die_joinable(tidptr): *tidptr = 0, wake joiners, SYS_exit(0).
	 * No stack access after the store, so the joiner may munmap the stack
	 * as soon as it observes tid == 0. */
__c23_die_joinable:
	/* movl $0, (%rdi) — imm32 store, hand-encoded (C7 07 imm32) */
	.byte	199, 7, 0, 0, 0, 0
	movl	$202, %eax			/* SYS_futex */
	movl	$129, %esi			/* FUTEX_WAKE | FUTEX_PRIVATE_FLAG */
	movl	$1, %edx			/* wake all (one) joiners */
	syscall
	movl	$60, %eax			/* SYS_exit */
	xorl	%edi, %edi
	syscall
	jmp	__c23_die_joinable		/* unreachable */
	.size	__c23_die_joinable, .-__c23_die_joinable

	.section .note.GNU-stack,"",@progbits
