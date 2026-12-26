	.text
	.file	"xa_w128_stack_rev.c"
	.globl	w128stack_rev_run               # -- Begin function w128stack_rev_run
	.p2align	4, 0x90
	.type	w128stack_rev_run,@function
w128stack_rev_run:                      # @w128stack_rev_run
	.cfi_startproc
# %bb.0:
	pushq	%rbx
	.cfi_def_cfa_offset 16
	subq	$144, %rsp
	.cfi_def_cfa_offset 160
	.cfi_offset %rbx, -16
	movabsq	$1147797409030816545, %rax      # imm = 0xFEDCBA987654321
	movq	%rax, 120(%rsp)
	movabsq	$1311768467463790320, %rax      # imm = 0x123456789ABCDEF0
	movq	%rax, 112(%rsp)
	movq	112(%rsp), %rax
	movq	120(%rsp), %rbx
	movl	$11, %edi
	movl	$22, %esi
	movl	$33, %edx
	movl	$44, %ecx
	movl	$55, %r8d
	movl	$66, %r9d
	pushq	%rbx
	.cfi_adjust_cfa_offset 8
	pushq	%rax
	.cfi_adjust_cfa_offset 8
	call	w128stack_f@PLT
	addq	$16, %rsp
	.cfi_adjust_cfa_offset -16
	movq	$0, 128(%rsp)
	movabsq	$-68719476736, %rax             # imm = 0xFFFFFFF000000000
	movq	%rax, 136(%rsp)
	movq	$-1, (%rsp)
	movabsq	$68719476735, %rax              # imm = 0xFFFFFFFFF
	movq	%rax, 8(%rsp)
	movq	dirty_ok@GOTPCREL(%rip), %rbx
	movl	$0, (%rbx)
	movzbl	140(%rsp), %eax
	andl	$15, %eax
	movb	%al, 108(%rsp)
	movl	$0, 104(%rsp)
	movq	$0, 96(%rsp)
	movq	104(%rsp), %rsi
	xorl	%edi, %edi
	call	w128dirty0@PLT
	orl	%eax, (%rbx)
	movb	$0, 92(%rsp)
	movl	$0, 88(%rsp)
	movq	$0, 80(%rsp)
	movq	88(%rsp), %rsi
	xorl	%edi, %edi
	call	w128dirty0@PLT
	addl	%eax, %eax
	orl	%eax, (%rbx)
	movb	$0, 76(%rsp)
	movl	$0, 72(%rsp)
	movq	$5, 64(%rsp)
	movq	72(%rsp), %rsi
	movl	$5, %edi
	call	w128dirty0@PLT
	xorl	%ecx, %ecx
	testl	%eax, %eax
	sete	%cl
	shll	$2, %ecx
	orl	%ecx, (%rbx)
	movl	8(%rsp), %eax
	movq	(%rsp), %rdi
	movzbl	12(%rsp), %ecx
	andl	$15, %ecx
	movb	%cl, 60(%rsp)
	movl	%eax, 56(%rsp)
	movq	%rdi, 48(%rsp)
	movq	56(%rsp), %rsi
	call	w128dirtym1@PLT
	shll	$3, %eax
	orl	%eax, (%rbx)
	movb	$15, 44(%rsp)
	movl	$-1, 40(%rsp)
	movq	$-1, 32(%rsp)
	movq	40(%rsp), %rsi
	movq	$-1, %rdi
	call	w128dirtym1@PLT
	xorl	%ecx, %ecx
	cmpl	$1, %eax
	sete	%cl
	shll	$4, %ecx
	orl	%ecx, (%rbx)
	movb	$0, 28(%rsp)
	movl	$0, 24(%rsp)
	movq	$5, 16(%rsp)
	movq	24(%rsp), %rsi
	movl	$5, %edi
	call	w128dirtym1@PLT
	xorl	%ecx, %ecx
	testl	%eax, %eax
	sete	%cl
	shll	$5, %ecx
	orl	%ecx, (%rbx)
	addq	$144, %rsp
	.cfi_def_cfa_offset 16
	popq	%rbx
	.cfi_def_cfa_offset 8
	ret
.Lfunc_end0:
	.size	w128stack_rev_run, .Lfunc_end0-w128stack_rev_run
	.cfi_endproc
                                        # -- End function
	.ident	"clang version 15.0.1 (https://github.com/llvm/llvm-project b73d2c8c720a8c8e6e73b11be4e27afa6cb75bdf)"
	.section	".note.GNU-stack","",@progbits
	.addrsig
