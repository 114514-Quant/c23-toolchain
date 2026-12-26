# W5-A-SSE - SSE unaligned packed move: movups (all forms)
# AT&T syntax
# Note: c23cc rejects every movups form, so this file is kept separate from
# sse_mov.s; see REPORT.md for the recorded rejection.

	.text

# ==== movups: reg-reg ====
	movups	%xmm0, %xmm1
	movups	%xmm6, %xmm7
	movups	%xmm10, %xmm11
	movups	%xmm14, %xmm15

# ==== movups: memory load ====
	movups	(%rsp), %xmm0
	movups	-16(%rbp), %xmm2
	movups	(%r10), %xmm12

# ==== movups: memory store ====
	movups	%xmm4, (%rsp)
	movups	%xmm5, (%rsp)
	movups	%xmm15, 48(%rsp)
	movups	%xmm13, -32(%rbp)
