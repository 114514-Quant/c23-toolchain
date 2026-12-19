# tests/asm_cov/shift/muldiv.s
# Multiplication, division and sign-extension instructions:
# imul (1/2/3-operand), mul, div, idiv, cbw/cwde/cdqe, cwd/cdq/cqo.
# AT&T syntax, one instruction per line, grouped by form.
	.text

# --- setup moves (scratch values) ---
	movq	$7, %rax
	movq	$11, %rbx
	movq	$-3, %rcx
	movl	$100, %edx
	movw	$12, %si
	movb	$5, %dil

# --- imul, one-operand form (rax:rdx = rax * rm) ---
	imulw	%si
	imull	%eax
	imull	%edx
	imulq	%rbx
	imulq	%rcx
	imulq	(%rax)

# --- mul, one-operand form ---
	mulb	%dil
	mulw	%si
	mull	%eax
	mull	%edx
	mulq	%rbx
	mulq	%rcx
	mulq	(%rax)

# --- div, one-operand form ---
	divb	%dil
	divw	%si
	divl	%eax
	divl	%edx
	divq	%rbx
	divq	%rcx
	divq	(%rax)

# --- idiv, one-operand form ---
	idivb	%dil
	idivw	%si
	idivl	%eax
	idivl	%edx
	idivq	%rbx
	idivq	%rcx
	idivq	(%rax)

# --- imul, two-operand form (dst = dst * src) ---
	imulw	%si, %di
	imull	%eax, %edx
	imull	%ebx, %ecx
	imulq	%rbx, %rax
	imulq	%rcx, %r8
	imulq	(%rax), %r9
	imulq	$2, %rax

# --- imul, three-operand form (dst = src * imm) ---
	imulw	$3, %si, %di
	imull	$4, %eax, %edx
	imull	$-1, %ebx, %ecx
	imulq	$5, %rbx, %rax
	imulq	$-7, %rcx, %r8
	imulq	$1000, (%rax), %r9
	imulq	$305419896, %rdx, %r10

# --- sign extension: byte/word forms ---
	cbtw
	cwtl
	cwtd
	cltd
	cltq
	cdq
	cdqe
	cqto
	cqo
