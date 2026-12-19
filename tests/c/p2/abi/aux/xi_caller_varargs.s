	.text
	.rodata
	.p2align	3                               # -- Begin function run
.LCPI0_0:
	.quad	4611686018427387904# double 2
.LCPI0_1:
	.quad	4616189618054758400# double 4
.LCPI0_2:
	.quad	4618441417868443648# double 6
.LCPI0_3:
	.quad	4620693217682128896# double 8
.LCPI0_4:
	.quad	4621819117588971520# double 10
	.text
	.globl	run
	.p2align 4
	.type	run,@function
run:                                    # @run
# %bb.0:
	pushq	%rbx
	movsd	.LCPI0_0(%rip), %xmm0           # xmm0 = mem[0],zero
	movsd	.LCPI0_1(%rip), %xmm1           # xmm1 = mem[0],zero
	movsd	.LCPI0_2(%rip), %xmm2           # xmm2 = mem[0],zero
	movsd	.LCPI0_3(%rip), %xmm3           # xmm3 = mem[0],zero
	movsd	.LCPI0_4(%rip), %xmm4           # xmm4 = mem[0],zero
	movl	$6, %edi
	movl	$1, %esi
	movl	$3, %edx
	movl	$5, %ecx
	movl	$7, %r8d
	movl	$9, %r9d
	movb	$5, %al
	call	vsum
	movq	%rax, %rbx
	movl	$3, %edi
	movl	$7, %esi
	movsd	.LCPI0_3(%rip), %xmm0           # xmm0 = mem[0],zero
	movl	$9, %edx
	movb	$1, %al
	call	vsum
	imulq	$100, %rax, %rax
	addq	%rbx, %rax
	popq	%rbx
	ret
.Lfunc_end0:
	.size	run, .Lfunc_end0-run
                                        # -- End function
