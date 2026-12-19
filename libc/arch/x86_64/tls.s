/* tls.s — thread-pointer helpers (phase 2, ELEC-517).
 *
 * The c23cc assembler has no %fs: segment-override operand support, so the
 * fs-relative load is emitted as a decimal .byte sequence (64 48 8b 04 25
 * 00 00 00 00 = `mov %fs:0, %rax`, verified against GNU as).
 */
	.text

	.globl	__c23_tp
	.type	__c23_tp, @function
	/* mov %fs:0, %rax; ret — returns the thread pointer (the TCB address). */
__c23_tp:
	.byte	100, 72, 139, 4, 37, 0, 0, 0, 0
	ret
	.size	__c23_tp, .-__c23_tp

	.globl	__set_thread_area
	.type	__set_thread_area, @function
	/* arch_prctl(ARCH_SET_FS=0x1002, tp): rdi = tp */
__set_thread_area:
	movq	%rdi, %rsi			/* addr */
	movl	$4098, %edi			/* ARCH_SET_FS */
	movl	$158, %eax			/* SYS_arch_prctl */
	syscall
	ret
	.size	__set_thread_area, .-__set_thread_area

	.section .note.GNU-stack,"",@progbits
