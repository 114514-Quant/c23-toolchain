	.text
	.file	"xa_w65_caller.c"
	.globl	run65                           # -- Begin function run65
	.p2align	4, 0x90
	.type	run65,@function
run65:                                  # @run65
	.cfi_startproc
# %bb.0:
	push	%rbx
	.cfi_def_cfa_offset 16
	subq	$80, %rsp
	.cfi_def_cfa_offset 96
	.cfi_offset %rbx, -16
	movabs	$10000000000000000, %rdi        # imm = 0x2386F26FC10000
	movq	%rdi, 32(%rsp)
	movb	$0, 40(%rsp)
	movq	40(%rsp), %rsi
	call	half65@PLT
	movq	%rax, %rbx
	movq	%rax, 64(%rsp)
	movq	%rdx, 72(%rsp)
	movb	$0, 24(%rsp)
	movq	$5, 16(%rsp)
	movq	24(%rsp), %rsi
	movb	$0, 8(%rsp)
	movq	$100, (%rsp)
	movq	8(%rsp), %r8
	movl	$5, %edi
	movl	$100, %ecx
	movl	$3, %edx
	call	mix65@PLT
	movq	%rax, 48(%rsp)
	movq	%rdx, 56(%rsp)
	subq	%rax, %rbx
	movq	%rbx, %rax
	addq	$80, %rsp
	.cfi_def_cfa_offset 16
	pop	%rbx
	.cfi_def_cfa_offset 8
	ret
.Lfunc_end0:
	.size	run65, .Lfunc_end0-run65
	.cfi_endproc
                                        # -- End function
	.globl	run128lo                        # -- Begin function run128lo
	.p2align	4, 0x90
	.type	run128lo,@function
run128lo:                               # @run128lo
	.cfi_startproc
# %bb.0:
	movl	$1000000, %edi                  # imm = 0xF4240
	xorl	%esi, %esi
	jmp	sq128@PLT                       # TAILCALL
.Lfunc_end1:
	.size	run128lo, .Lfunc_end1-run128lo
	.cfi_endproc
                                        # -- End function
	.ident	"clang version 15.0.1 (https://github.com/llvm/llvm-project b73d2c8c720a8c8e6e73b11be4e27afa6cb75bdf)"
	.section	".note.GNU-stack","",@progbits
	.addrsig
