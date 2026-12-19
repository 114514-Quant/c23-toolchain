/* sigrestorer.s — signal return trampoline. lean-c23 W2-LIBC-START.
 *
 * The x86-64 kernel requires SA_RESTORER: the signal frame the kernel builds
 * returns into this trampoline, which invokes SYS_rt_sigreturn so the kernel
 * can unwind the signal frame and restore the interrupted context.
 */
	.text
	.globl	__c23_sigrestorer
	.type	__c23_sigrestorer, @function
__c23_sigrestorer:
	movl	$15, %eax			/* __NR_rt_sigreturn */
	syscall					/* never returns */
	.size	__c23_sigrestorer, .-__c23_sigrestorer

	.section .note.GNU-stack,"",@progbits
