# tests/asm_cov/shift/shift.s
# Shift and rotate instructions: shl/sal/shr/sar/rol/ror
# Operand forms: imm8 count, implicit 1-count, %cl count; widths b/w/l/q.
# AT&T syntax, one instruction per line, grouped by mnemonic and form.
	.text

# --- shl (sal) with immediate count ---
	shlb	$0, %al
	shlb	$1, %bl
	shlb	$7, %cl
	shlb	$31, %dl
	shlw	$1, %si
	shlw	$8, %di
	shlw	$15, %bp
	shll	$1, %eax
	shll	$4, %ebx
	shll	$11, %ecx
	shll	$31, %edx
	shlq	$0, %rax
	shlq	$1, %rbx
	shlq	$5, %rcx
	shlq	$17, %rsi
	shlq	$63, %rdi

# --- shl with implicit 1 count (single-operand form) ---
	shlb	%al
	shlw	%si
	shll	%eax
	shlq	%rax
	shlq	%r8
	shlq	%r15

# --- shl with %cl count ---
	shlb	%cl, %al
	shlb	%cl, %r9b
	shlw	%cl, %si
	shlw	%cl, %r10w
	shll	%cl, %eax
	shll	%cl, %r11d
	shlq	%cl, %rax
	shlq	%cl, %r12

# --- shl with memory operand ---
	shlq	$2, (%rax)
	shlq	%cl, -8(%rbp)
	shll	$3, 16(%rsp)

# --- shr with immediate count ---
	shrb	$1, %al
	shrb	$6, %bl
	shrw	$1, %si
	shrw	$9, %di
	shrl	$1, %eax
	shrl	$13, %ebx
	shrq	$1, %rax
	shrq	$2, %rbx
	shrq	$29, %rcx
	shrq	$63, %rdx

# --- shr with implicit 1 count ---
	shrb	%al
	shrw	%si
	shrl	%eax
	shrq	%rax
	shrq	%r13

# --- shr with %cl count ---
	shrb	%cl, %al
	shrw	%cl, %di
	shrl	%cl, %eax
	shrq	%cl, %rax
	shrq	%cl, %r14

# --- sar with immediate count ---
	sarb	$1, %al
	sarb	$3, %bl
	sarw	$1, %si
	sarw	$14, %di
	sarl	$1, %eax
	sarl	$21, %ebx
	sarq	$1, %rax
	sarq	$3, %rbx
	sarq	$40, %rcx
	sarq	$63, %rdx

# --- sar with implicit 1 count ---
	sarb	%al
	sarw	%si
	sarl	%eax
	sarq	%rax
	sarq	%r15

# --- sar with %cl count ---
	sarb	%cl, %al
	sarw	%cl, %di
	sarl	%cl, %eax
	sarq	%cl, %rax
	sarq	%cl, %r8

# --- rol with immediate count ---
	rolb	$1, %al
	rolb	$4, %bl
	rolw	$1, %si
	rolw	$12, %di
	roll	$1, %eax
	roll	$7, %ebx
	rolq	$1, %rax
	rolq	$11, %rbx
	rolq	$60, %rcx

# --- rol with implicit 1 count ---
	rolb	%al
	rolw	%si
	roll	%eax
	rolq	%rax

# --- rol with %cl count ---
	rolb	%cl, %al
	rolw	%cl, %di
	roll	%cl, %eax
	rolq	%cl, %rax

# --- ror with immediate count ---
	rorb	$1, %al
	rorb	$5, %bl
	rorw	$1, %si
	rorw	$9, %di
	rorl	$1, %eax
	rorl	$19, %ebx
	rorq	$1, %rax
	rorq	$13, %rbx
	rorq	$48, %rcx

# --- ror with implicit 1 count ---
	rorb	%al
	rorw	%si
	rorl	%eax
	rorq	%rax

# --- ror with %cl count ---
	rorb	%cl, %al
	rorw	%cl, %si
	rorl	%cl, %eax
	rorq	%cl, %rax

# --- sal alias of shl ---
	salb	$2, %al
	salw	$2, %si
	sall	$2, %eax
	salq	$2, %rax
	salq	%cl, %rax
	salq	%rax
