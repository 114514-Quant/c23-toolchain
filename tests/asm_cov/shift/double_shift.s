# tests/asm_cov/shift/double_shift.s
# Double-precision (two-operand) shifts: shld/shrd.
# Forms: imm8 count and %cl count, register and memory destinations.
# AT&T syntax: shld imm, src, dst  (Intel: shld dst, src, imm).
	.text

# --- setup moves (scratch values) ---
	movq	$1085102592594025103, %rax
	movq	$1311768467294899696, %rbx
	movl	$1437226410, %ecx
	movw	$15420, %dx

# --- shld with immediate count, register-register ---
	shldw	$1, %dx, %si
	shldw	$8, %dx, %si
	shldl	$1, %ecx, %eax
	shldl	$4, %ecx, %eax
	shldl	$31, %ecx, %ebx
	shldq	$1, %rbx, %rax
	shldq	$12, %rbx, %rax
	shldq	$63, %rbx, %r8

# --- shld with %cl count ---
	shldw	%cl, %dx, %si
	shldl	%cl, %ecx, %eax
	shldq	%cl, %rbx, %rax
	shldq	%cl, %r9, %r8

# --- shld with memory destination ---
	shldq	$3, %rbx, (%rax)
	shldl	%cl, %ecx, (%rax)

# --- shrd with immediate count, register-register ---
	shrdw	$1, %dx, %si
	shrdw	$8, %dx, %si
	shrdl	$1, %ecx, %eax
	shrdl	$4, %ecx, %eax
	shrdl	$31, %ecx, %ebx
	shrdq	$1, %rbx, %rax
	shrdq	$12, %rbx, %rax
	shrdq	$63, %rbx, %r8

# --- shrd with %cl count ---
	shrdw	%cl, %dx, %si
	shrdl	%cl, %ecx, %eax
	shrdq	%cl, %rbx, %rax
	shrdq	%cl, %r9, %r8

# --- shrd with memory destination ---
	shrdq	$3, %rbx, (%rax)
	shrdl	%cl, %ecx, (%rax)
