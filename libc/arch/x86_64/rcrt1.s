/* rcrt1.s — self-relocating process entry point for static PIE links.
 *
 * PIE-CORE: when c23cc links with `-fPIE -pie`, the program is a static
 * ET_DYN image loaded by the kernel at a random base address.  Before any
 * C code can run, the absolute data words the linker emitted as
 * R_X86_64_RELATIVE relocations must be completed with the runtime load
 * base — there is no dynamic loader to do it.
 *
 * This file is assembled to lib/rcrt1.o and prepended to every `-pie`
 * link (C/Driver/Main.lean).  It:
 *   1. computes the load base as (runtime &_DYNAMIC) - (link-time
 *      &_DYNAMIC), where the link-time value is read from the
 *      rcrt1_dyn_slot data word BEFORE it is relocated;
 *   2. walks _DYNAMIC for DT_RELA / DT_RELASZ;
 *   3. applies every R_X86_64_RELATIVE entry (type 8, 24-byte Elf64_Rela):
 *      *(u64*)(base + r_offset) = base + r_addend;
 *   4. stores the base into __c23_load_base (libc/src/process/start.c
 *      adds it to the PT_TLS p_vaddr when locating the TLS template);
 *   5. falls through to the exact crt1.s argument setup and calls
 *      __libc_start_main.
 *
 * Only registers are used — no memory outside the image is touched, and
 * no relocation is needed for any instruction here: every data reference
 * is %rip-relative against a symbol defined in this image, so the
 * assembler/linker resolves it at link time.
 */
	.text
	.globl	_start
	.type	_start, @function
_start:
	/* 1. load base = runtime &_DYNAMIC - link-time &_DYNAMIC */
	leaq	_DYNAMIC(%rip), %r12		/* runtime address of _DYNAMIC */
	movq	rcrt1_dyn_slot(%rip), %r13	/* link-time value, pre-reloc */
	subq	%r13, %r12			/* r12 = load base */

	/* 2. walk _DYNAMIC for DT_RELA (7) and DT_RELASZ (8) */
	xorl	%r14d, %r14d			/* rela array address */
	xorl	%r15d, %r15d			/* rela array byte size */
	leaq	_DYNAMIC(%rip), %r13
1:
	movq	(%r13), %rax			/* d_tag */
	testq	%rax, %rax
	je	2f				/* DT_NULL: end of table */
	cmpq	$7, %rax
	jne	3f
	movq	8(%r13), %r14			/* DT_RELA: d_val = vaddr */
	jmp	4f
3:
	cmpq	$8, %rax
	jne	4f
	movq	8(%r13), %r15			/* DT_RELASZ: d_val = bytes */
4:
	addq	$16, %r13			/* next Elf64_Dyn */
	jmp	1b
2:

	/* 3. apply the R_X86_64_RELATIVE entries */
	testq	%r14, %r14
	je	6f
	addq	%r12, %r14			/* runtime rela address */
	leaq	(%r14,%r15,1), %r13		/* one-past-the-end cursor */
5:
	cmpq	%r13, %r14
	jae	6f
	movq	(%r14), %rdi			/* r_offset */
	movq	8(%r14), %rax			/* r_info */
	testl	%eax, %eax
	je	7f				/* skip empty padding entry */
	cmpl	$8, %eax			/* R_X86_64_RELATIVE only */
	jne	7f
	addq	%r12, %rdi			/* runtime address of the field */
	movq	16(%r14), %rsi			/* r_addend */
	addq	%r12, %rsi			/* value = base + addend */
	movq	%rsi, (%rdi)
7:
	addq	$24, %r14			/* next Elf64_Rela */
	jmp	5b
6:

	/* 4. publish the load base for start.c's PT_TLS fixup */
	leaq	__c23_load_base(%rip), %rdi
	movq	%r12, (%rdi)

	/* 5. the crt1.s process-start sequence, unchanged */
	xorl	%ebp, %ebp			/* outermost stack frame */
	movq	(%rsp), %rsi			/* argc */
	leaq	8(%rsp), %rdx			/* argv */
	leaq	8(%rdx,%rsi,8), %rcx		/* envp = argv + argc + 1 */
	leaq	main(%rip), %rdi		/* main */
	andq	$-16, %rsp			/* 16-byte alignment for the call */
	xorl	%eax, %eax			/* standard varargs/callee marker */
	call	__libc_start_main
	hlt					/* unreachable: __libc_start_main exits */
	.size	_start, .-_start

	.data
	.align	8
	.globl	rcrt1_dyn_slot
rcrt1_dyn_slot:
	.quad	_DYNAMIC			/* link-time &_DYNAMIC; the
						   RELATIVE reloc rcrt1.s itself
						   applies overwrites it with
						   base + link-time value */

	.section .note.GNU-stack,"",@progbits
