# W5-A-SSE - SSE bitwise logic: andps/andpd, orps/orpd, xorps/xorpd, pxor
# AT&T syntax

	.text

# ==== andps/andpd: reg-reg and memory ====
	andps	%xmm0, %xmm1
	andps	%xmm8, %xmm9
	andps	(%rsp), %xmm2
	andpd	%xmm3, %xmm4
	andpd	%xmm10, %xmm11
	andpd	(%rax), %xmm5

# ==== orps/orpd: reg-reg and memory ====
	orps	%xmm0, %xmm1
	orps	%xmm11, %xmm12
	orps	(%rsp), %xmm6
	orpd	%xmm2, %xmm3
	orpd	%xmm13, %xmm14
	orpd	(%rbx), %xmm7

# ==== xorps/xorpd: reg-reg and memory ====
	xorps	%xmm0, %xmm1
	xorps	%xmm13, %xmm14
	xorps	(%rsp), %xmm4
	xorpd	%xmm5, %xmm6
	xorpd	%xmm15, %xmm8
	xorpd	(%rcx), %xmm9

# ==== pxor: reg-reg and memory, zeroing idiom ====
	pxor	%xmm0, %xmm1
	pxor	%xmm9, %xmm10
	pxor	(%rsp), %xmm7
	pxor	%xmm0, %xmm0
	pxor	%xmm15, %xmm15
