	.text
	.globl	i2add                           # -- Begin function i2add
	.p2align 4
	.type	i2add,@function
i2add:                                  # @i2add
# %bb.0:
	movabsq	$-4294967296, %rcx              # imm = 0xFFFFFFFF00000000
	leal	(%rdi,%rsi), %eax
	andq	%rcx, %rdi
	addq	%rsi, %rdi
	andq	%rcx, %rdi
	orq	%rdi, %rax
	ret
.Lfunc_end0:
	.size	i2add, .Lfunc_end0-i2add
                                        # -- End function
	.globl	i2sum                           # -- Begin function i2sum
	.p2align 4
	.type	i2sum,@function
i2sum:                                  # @i2sum
# %bb.0:
	movq	%rdi, %rax
	shlq	$32, %rax
	addq	%rdi, %rax
	sarq	$32, %rax
	addq	%rsi, %rax
	ret
.Lfunc_end1:
	.size	i2sum, .Lfunc_end1-i2sum
                                        # -- End function
