# tests/asm_cov/shift/bitops.s
# Bit manipulation instructions: bswap, bt/bts/btr/btc, bsf/bsr,
# popcnt/lzcnt/tzcnt (BMI1/LZCNT/POPCNT encodings).
# AT&T syntax, grouped by mnemonic and operand form.
	.text

# --- setup moves (scratch values) ---
	movq	$81985529216486895, %rax
	movq	$16045690984501745342, %rbx
	movl	$2779096485, %ecx
	movw	$23445, %dx
	movq	$1, %r8
	movq	$63, %r9

# --- bswap (32- and 64-bit) ---
	bswapl	%eax
	bswapl	%ebx
	bswapl	%ecx
	bswapl	%edx
	bswapq	%rax
	bswapq	%rbx
	bswapq	%r8
	bswapq	%r15

# --- bt: immediate bit, register bit, memory forms ---
	btl	$0, %eax
	btl	$15, %ecx
	btl	$31, %edx
	btq	$0, %rax
	btq	$32, %rbx
	btq	$63, %r8
	btq	%r8, %rax
	btq	%r9, %rbx
	btl	%ecx, %edx
	btw	%dx, (%rax)
	btl	%ecx, (%rax)
	btq	%r9, (%rbx)

# --- bts: set bit ---
	btsl	$1, %eax
	btsl	$17, %ecx
	btsq	$1, %rax
	btsq	$40, %rbx
	btsq	%r8, %rax
	btsq	%r9, %rbx
	btsl	%ecx, (%rax)
	btsq	%r9, (%rbx)

# --- btr: reset bit ---
	btrl	$2, %eax
	btrl	$18, %ecx
	btrq	$2, %rax
	btrq	$50, %rbx
	btrq	%r8, %rax
	btrq	%r9, %rbx
	btrl	%ecx, (%rax)
	btrq	%r9, (%rbx)

# --- btc: complement bit ---
	btcl	$3, %eax
	btcl	$19, %ecx
	btcq	$3, %rax
	btcq	$60, %rbx
	btcq	%r8, %rax
	btcq	%r9, %rbx
	btcl	%ecx, (%rax)
	btcq	%r9, (%rbx)

# --- bsf / bsr (bit scan) ---
	bsfw	%dx, %si
	bsfl	%ecx, %eax
	bsfl	%edx, %ebx
	bsfq	%rax, %rcx
	bsfq	%rbx, %r8
	bsfq	(%rax), %r9
	bsrw	%dx, %si
	bsrl	%ecx, %eax
	bsrl	%edx, %ebx
	bsrq	%rax, %rcx
	bsrq	%rbx, %r8
	bsrq	(%rax), %r9

# --- popcnt (POPCNT) ---
	popcntw	%dx, %si
	popcntl	%ecx, %eax
	popcntl	%edx, %ebx
	popcntq	%rax, %rcx
	popcntq	%rbx, %r8
	popcntq	(%rax), %r9

# --- lzcnt (LZCNT) ---
	lzcntw	%dx, %si
	lzcntl	%ecx, %eax
	lzcntl	%edx, %ebx
	lzcntq	%rax, %rcx
	lzcntq	%rbx, %r8
	lzcntq	(%rax), %r9

# --- tzcnt (BMI1) ---
	tzcntw	%dx, %si
	tzcntl	%ecx, %eax
	tzcntl	%edx, %ebx
	tzcntq	%rax, %rcx
	tzcntq	%rbx, %r8
	tzcntq	(%rax), %r9
