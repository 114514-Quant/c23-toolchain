# W5-A-SSE - SSE scalar arithmetic: add/sub/mul/div/sqrt/min/max (ss/sd)
# AT&T syntax, one instruction per line, grouped by operand form.

	.text

# ==== addss: reg-reg ====
	addss	%xmm0, %xmm1
	addss	%xmm2, %xmm3
	addss	%xmm8, %xmm9
	addss	%xmm14, %xmm15

# ==== addsd: reg-reg ====
	addsd	%xmm0, %xmm1
	addsd	%xmm4, %xmm5
	addsd	%xmm10, %xmm11
	addsd	%xmm15, %xmm8

# ==== addss/addsd: memory source ====
	addss	(%rsp), %xmm0
	addss	-8(%rbp), %xmm13
	addss	(%r10), %xmm6
	addsd	(%rax), %xmm4
	addsd	32(%rsp), %xmm14
	addsd	(%r11), %xmm7

# ==== subss/subsd: reg-reg ====
	subss	%xmm0, %xmm1
	subss	%xmm13, %xmm14
	subss	(%rsp), %xmm2
	subsd	%xmm2, %xmm3
	subsd	%xmm15, %xmm8

# ==== subss/subsd: memory source ====
	subss	-16(%rbp), %xmm9
	subsd	(%rbx), %xmm5
	subsd	48(%rsp), %xmm12

# ==== mulss/mulsd: reg-reg and memory ====
	mulss	%xmm0, %xmm1
	mulss	%xmm9, %xmm15
	mulss	(%rsp), %xmm6
	mulsd	%xmm2, %xmm3
	mulsd	(%rax), %xmm7
	mulsd	64(%rsp), %xmm10

# ==== divss/divsd: reg-reg and memory ====
	divss	%xmm0, %xmm1
	divss	(%rsp), %xmm10
	divss	-24(%rbp), %xmm11
	divsd	(%rbx), %xmm11
	divsd	80(%rsp), %xmm13

# ==== sqrtss/sqrtsd: reg-reg and memory ====
	sqrtss	%xmm0, %xmm1
	sqrtss	%xmm12, %xmm14
	sqrtss	(%rsp), %xmm12
	sqrtsd	%xmm2, %xmm3
	sqrtsd	(%rax), %xmm13
	sqrtsd	96(%rsp), %xmm15

# ==== minss/minsd: reg-reg and memory ====
	minss	%xmm0, %xmm1
	minss	(%rsp), %xmm14
	minss	-40(%rbp), %xmm8
	minsd	%xmm2, %xmm3
	minsd	(%rax), %xmm15
	minsd	128(%rsp), %xmm9

# ==== maxss/maxsd: reg-reg and memory ====
	maxss	%xmm0, %xmm1
	maxss	(%rsp), %xmm8
	maxss	-48(%rbp), %xmm10
	maxsd	%xmm2, %xmm3
	maxsd	(%rax), %xmm9
	maxsd	144(%rsp), %xmm11
