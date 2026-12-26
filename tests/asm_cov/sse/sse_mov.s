# W5-A-SSE - SSE data movement: movss/movsd/movaps/movups/movapd/movd/movq
# AT&T syntax, one instruction per line, grouped by operand form.

	.text

# ==== movss: reg-reg (low and high xmm) ====
	movss	%xmm0, %xmm1
	movss	%xmm2, %xmm3
	movss	%xmm8, %xmm9
	movss	%xmm14, %xmm15

# ==== movss: load from memory ====
	movss	(%rsp), %xmm0
	movss	-8(%rbp), %xmm1
	movss	16(%rax), %xmm8
	movss	(%r10), %xmm15

# ==== movss: store to memory ====
	movss	%xmm0, (%rsp)
	movss	%xmm7, -12(%rbp)
	movss	%xmm9, 24(%rsp)
	movss	%xmm15, (%r11)

# ==== movsd: reg-reg ====
	movsd	%xmm0, %xmm1
	movsd	%xmm4, %xmm5
	movsd	%xmm10, %xmm11
	movsd	%xmm15, %xmm8

# ==== movsd: memory load / store ====
	movsd	(%rsp), %xmm0
	movsd	-16(%rbp), %xmm2
	movsd	%xmm1, (%rsp)
	movsd	%xmm12, -24(%rbp)
	movsd	%xmm13, (%r9)

# ==== movaps: reg-reg and memory ====
	movaps	%xmm0, %xmm1
	movaps	%xmm4, %xmm5
	movaps	%xmm8, %xmm9
	movaps	(%rsp), %xmm2
	movaps	%xmm3, (%rsp)
	movaps	%xmm14, -32(%rbp)

# ==== movups moved to sse_movups.s (c23cc rejects movups; kept separate so the
# ==== rest of this file stays byte-comparable) ====

# ==== movapd: reg-reg and memory ====
	movapd	%xmm0, %xmm1
	movapd	%xmm12, %xmm13
	movapd	(%rsp), %xmm6
	movapd	%xmm7, (%rsp)

# ==== movd: 32-bit GPR/memory <-> xmm ====
	movd	%eax, %xmm0
	movd	%r9d, %xmm10
	movd	%xmm0, %eax
	movd	%xmm11, %r10d
	movd	(%rsp), %xmm1
	movd	%xmm2, (%rsp)
	movd	%xmm12, (%r8)

# ==== movq: 64-bit GPR/memory <-> xmm ====
	movq	%rax, %xmm0
	movq	%r11, %xmm13
	movq	%xmm0, %rax
	movq	%xmm14, %r9
	movq	(%rsp), %xmm2
	movq	%xmm3, (%rsp)
	movq	%xmm15, (%r12)
