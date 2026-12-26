# LOCKED (Leader-owned). Minimal startup used by `run_tests.py --cc host` until the libc task
# provides libc/arch/x86_64/crt1.s: calls main(argc, argv, envp) and exits with its result
# (no atexit handlers, no stdio flushing).
	.text
	.globl	_start
_start:
	xorl	%ebp, %ebp
	movq	(%rsp), %rdi
	leaq	8(%rsp), %rsi
	leaq	8(%rsi,%rdi,8), %rdx
	andq	$-16, %rsp
	call	main
	movl	%eax, %edi
	movl	$231, %eax
	syscall
	hlt
