/* crt1.s — process entry point. lean-c23 W2-LIBC-START + PH2-PTHREAD-CORE.
 *
 * System V AMD64 process start (Linux): rsp -> argc, argv..., NULL, envp...,
 * NULL, auxv. Hands the main function, argc, argv and envp to
 * __libc_start_main (libc/src/process/start.c), which sets up the thread
 * pointer / TCB, runs the .init_array constructors, calls main and
 * terminates via exit().
 *
 * The .init_array / .fini_array bounds (__init_array_start/end,
 * __fini_array_start/end, __preinit_array_start/end) are provided by the
 * linker (C23/Link/Layout.lean), which defines them for every program —
 * empty ranges when the program has no constructor arrays.
 */
	.text
	.globl	_start
	.type	_start, @function
_start:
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

	.section .note.GNU-stack,"",@progbits
