	.text
	.file	"xa_w128_stack.c"
	.globl	w128stack_f                     # -- Begin function w128stack_f
	.p2align	4, 0x90
	.type	w128stack_f,@function
w128stack_f:                            # @w128stack_f
	.cfi_startproc
# %bb.0:
	movq	8(%rsp), %rax
	movq	16(%rsp), %r10
	xorl	$11, %edi
	xorl	$22, %esi
	orl	%edi, %esi
	xorl	$33, %edx
	xorl	$44, %ecx
	orl	%edx, %ecx
	orl	%esi, %ecx
	xorl	$55, %r8d
	xorl	%edx, %edx
	orl	%ecx, %r8d
	sete	%dl
	movq	seen_args@GOTPCREL(%rip), %rcx
	movl	%edx, (%rcx)
	movabsq	$1311768467463790320, %rcx      # imm = 0x123456789ABCDEF0
	xorl	%edx, %edx
	cmpq	%rcx, %rax
	sete	%dl
	movq	seen_lo@GOTPCREL(%rip), %rax
	movl	%edx, (%rax)
	movabsq	$1147797409030816545, %rax      # imm = 0xFEDCBA987654321
	xorl	%ecx, %ecx
	cmpq	%rax, %r10
	sete	%cl
	movq	seen_hi@GOTPCREL(%rip), %rax
	movl	%ecx, (%rax)
	xorl	%eax, %eax
	cmpl	$66, %r9d
	sete	%al
	movq	seen_last@GOTPCREL(%rip), %rcx
	movl	%eax, (%rcx)
	ret
.Lfunc_end0:
	.size	w128stack_f, .Lfunc_end0-w128stack_f
	.cfi_endproc
                                        # -- End function
	.globl	w128dirty0                      # -- Begin function w128dirty0
	.p2align	4, 0x90
	.type	w128dirty0,@function
w128dirty0:                             # @w128dirty0
	.cfi_startproc
# %bb.0:
	movq	%rdi, -16(%rsp)
	movq	%rsi, -8(%rsp)
	movl	%esi, %eax
	movzbl	-4(%rsp), %ecx
	shlq	$32, %rcx
	orq	%rax, %rcx
	xorl	%eax, %eax
	orq	%rdi, %rcx
	sete	%al
	ret
.Lfunc_end1:
	.size	w128dirty0, .Lfunc_end1-w128dirty0
	.cfi_endproc
                                        # -- End function
	.globl	w128dirtym1                     # -- Begin function w128dirtym1
	.p2align	4, 0x90
	.type	w128dirtym1,@function
w128dirtym1:                            # @w128dirtym1
	.cfi_startproc
# %bb.0:
	movq	%rdi, -16(%rsp)
	movq	%rsi, -8(%rsp)
	movl	%esi, %eax
	movl	-4(%rsp), %ecx
	shlq	$32, %rcx
	orq	%rax, %rcx
	notq	%rcx
	movabsq	$68719476735, %rdx              # imm = 0xFFFFFFFFF
	andq	%rcx, %rdx
	notq	%rdi
	xorl	%eax, %eax
	orq	%rdx, %rdi
	sete	%al
	ret
.Lfunc_end2:
	.size	w128dirtym1, .Lfunc_end2-w128dirtym1
	.cfi_endproc
                                        # -- End function
	.ident	"clang version 15.0.1 (https://github.com/llvm/llvm-project b73d2c8c720a8c8e6e73b11be4e27afa6cb75bdf)"
	.section	".note.GNU-stack","",@progbits
	.addrsig
