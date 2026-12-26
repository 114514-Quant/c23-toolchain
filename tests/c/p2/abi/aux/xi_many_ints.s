	.text
	.globl	isum                            # -- Begin function isum
	.p2align 4
	.type	isum,@function
isum:                                   # @isum
# %bb.0:
	pushq	%rbx
	movq	40(%rsp), %r10
	movq	32(%rsp), %r11
	movq	24(%rsp), %rax
	movq	16(%rsp), %rbx
	leaq	(%rdi,%rsi,2), %rsi
	leaq	(%rdx,%rdx,2), %rdx
	addq	%rsi, %rdx
	leaq	(%rdx,%rcx,4), %rcx
	leaq	(%r8,%r8,4), %rdx
	addq	%rcx, %rdx
	leaq	(%r9,%r9,2), %rcx
	leaq	(%rdx,%rcx,2), %rcx
	leaq	(,%rbx,8), %rdx
	subq	%rbx, %rdx
	addq	%rcx, %rdx
	leaq	(%rdx,%rax,8), %rax
	leaq	(%r11,%r11,8), %rcx
	addq	%rax, %rcx
	leaq	(%r10,%r10,4), %rax
	leaq	(%rcx,%rax,2), %rax
	popq	%rbx
	ret
.Lfunc_end0:
	.size	isum, .Lfunc_end0-isum
                                        # -- End function
