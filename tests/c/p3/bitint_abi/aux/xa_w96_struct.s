	.text
	.file	"xa_w96_struct.c"
	.globl	mkone                           # -- Begin function mkone
	.p2align	4, 0x90
	.type	mkone,@function
mkone:                                  # @mkone
	.cfi_startproc
# %bb.0:
	movq	%rdi, %rax
	movq	%rdi, -16(%rsp)
	movq	%rsi, -8(%rsp)
	movl	%esi, -24(%rsp)
	movq	%rdi, -32(%rsp)
	movq	-24(%rsp), %rdx
	ret
.Lfunc_end0:
	.size	mkone, .Lfunc_end0-mkone
	.cfi_endproc
                                        # -- End function
	.globl	mkpair                          # -- Begin function mkpair
	.p2align	4, 0x90
	.type	mkpair,@function
mkpair:                                 # @mkpair
	.cfi_startproc
# %bb.0:
	movq	%rdi, %rax
	movq	%rsi, -16(%rsp)
	movq	%rdx, -8(%rsp)
	movl	%edx, 8(%rdi)
	movq	%rsi, (%rdi)
	movl	%ecx, 16(%rdi)
	ret
.Lfunc_end1:
	.size	mkpair, .Lfunc_end1-mkpair
	.cfi_endproc
                                        # -- End function
	.globl	getv                            # -- Begin function getv
	.p2align	4, 0x90
	.type	getv,@function
getv:                                   # @getv
	.cfi_startproc
# %bb.0:
	movq	16(%rsp), %rax
	movl	24(%rsp), %ecx
	movl	%ecx, -8(%rsp)
	movq	%rax, -16(%rsp)
	movq	-8(%rsp), %rdx
	ret
.Lfunc_end2:
	.size	getv, .Lfunc_end2-getv
	.cfi_endproc
                                        # -- End function
	.ident	"clang version 15.0.1 (https://github.com/llvm/llvm-project b73d2c8c720a8c8e6e73b11be4e27afa6cb75bdf)"
	.section	".note.GNU-stack","",@progbits
	.addrsig
