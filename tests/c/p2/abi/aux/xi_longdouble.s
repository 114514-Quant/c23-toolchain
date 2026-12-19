	.text
	.globl	ld3                             # -- Begin function ld3
	.p2align 4
	.type	ld3,@function
ld3:                                    # @ld3
# %bb.0:
	fldt	40(%rsp)
	fldt	24(%rsp)
	fldt	8(%rsp)
	faddp
	faddp
	ret
.Lfunc_end0:
	.size	ld3, .Lfunc_end0-ld3
                                        # -- End function
	.globl	ld10                            # -- Begin function ld10
	.p2align 4
	.type	ld10,@function
ld10:                                   # @ld10
# %bb.0:
	fldt	24(%rsp)
	fldt	8(%rsp)
	faddp
	fldt	40(%rsp)
	faddp
	fldt	56(%rsp)
	faddp
	fldt	72(%rsp)
	faddp
	fldt	88(%rsp)
	faddp
	fldt	104(%rsp)
	faddp
	fldt	120(%rsp)
	faddp
	fldt	136(%rsp)
	faddp
	fldt	152(%rsp)
	faddp
	ret
.Lfunc_end1:
	.size	ld10, .Lfunc_end1-ld10
                                        # -- End function
	.rodata
	.p2align	2                               # -- Begin function run
.LCPI2_0:
	.long	1073741824# float 2
.LCPI2_1:
	.long	1077936128# float 3
.LCPI2_2:
	.long	1082130432# float 4
.LCPI2_3:
	.long	1084227584# float 5
.LCPI2_4:
	.long	1086324736# float 6
.LCPI2_5:
	.long	1088421888# float 7
.LCPI2_6:
	.long	1090519040# float 8
.LCPI2_7:
	.long	1091567616# float 9
.LCPI2_8:
	.long	1092616192# float 10
	.text
	.globl	run
	.p2align 4
	.type	run,@function
run:                                    # @run
# %bb.0:
	subq	$120, %rsp
	fld1
	fld	%st(0)
	fstpt	96(%rsp)
	flds	.LCPI2_0(%rip)
	fld	%st(0)
	fstpt	80(%rsp)
	flds	.LCPI2_1(%rip)
	fld	%st(0)
	fstpt	64(%rsp)
	fxch	%st(2)
	fstpt	48(%rsp)
	fstpt	32(%rsp)
	fstpt	16(%rsp)
	flds	.LCPI2_2(%rip)
	fstpt	(%rsp)
	flds	.LCPI2_3(%rip)
	fstpt	-16(%rsp)
	flds	.LCPI2_4(%rip)
	fstpt	-32(%rsp)
	flds	.LCPI2_5(%rip)
	fstpt	-48(%rsp)
	flds	.LCPI2_6(%rip)
	fstpt	-64(%rsp)
	flds	.LCPI2_7(%rip)
	fstpt	-80(%rsp)
	flds	.LCPI2_8(%rip)
	fstpt	-96(%rsp)
	fldt	96(%rsp)
	fldt	80(%rsp)
	faddp
	fldt	64(%rsp)
	faddp
	fnstcw	-118(%rsp)
	movzwl	-118(%rsp), %eax
	orl	$3072, %eax                     # imm = 0xC00
	movw	%ax, -114(%rsp)
	fldcw	-114(%rsp)
	fistpq	-112(%rsp)
	fldcw	-118(%rsp)
	fldt	48(%rsp)
	fldt	32(%rsp)
	faddp
	fldt	16(%rsp)
	faddp
	fldt	(%rsp)
	faddp
	fldt	-16(%rsp)
	faddp
	fldt	-32(%rsp)
	faddp
	fldt	-48(%rsp)
	faddp
	fldt	-64(%rsp)
	faddp
	fldt	-80(%rsp)
	faddp
	fldt	-96(%rsp)
	faddp
	fnstcw	-120(%rsp)
	movzwl	-120(%rsp), %eax
	orl	$3072, %eax                     # imm = 0xC00
	movw	%ax, -116(%rsp)
	fldcw	-116(%rsp)
	fistpq	-104(%rsp)
	fldcw	-120(%rsp)
	imulq	$100, -104(%rsp), %rax
	addq	-112(%rsp), %rax
	addq	$120, %rsp
	ret
.Lfunc_end2:
	.size	run, .Lfunc_end2-run
                                        # -- End function
