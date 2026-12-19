# W5-A-SSE - SSE compare and convert: ucomis/comis, cvtsi2ss/sd, cvtt*2si, cvtss2sd/sd2ss
# AT&T syntax

	.text

# ==== ucomiss: reg-reg and memory ====
	ucomiss	%xmm0, %xmm1
	ucomiss	%xmm10, %xmm11
	ucomiss	(%rsp), %xmm2
	ucomiss	-8(%rbp), %xmm12

# ==== ucomisd: reg-reg and memory ====
	ucomisd	%xmm3, %xmm4
	ucomisd	%xmm13, %xmm14
	ucomisd	(%rax), %xmm5
	ucomisd	16(%rsp), %xmm15

# ==== comiss/comisd: reg-reg and memory ====
	comiss	%xmm0, %xmm1
	comiss	(%rsp), %xmm13
	comisd	%xmm2, %xmm3
	comisd	(%rbx), %xmm14

# ==== cvtss2sd / cvtsd2ss: reg-reg and memory ====
	cvtss2sd %xmm0, %xmm1
	cvtss2sd %xmm11, %xmm12
	cvtss2sd (%rsp), %xmm2
	cvtsd2ss %xmm3, %xmm4
	cvtsd2ss %xmm13, %xmm14
	cvtsd2ss (%rbx), %xmm5

# ==== cvtsi2ss: 32-bit source (register and memory) ====
	cvtsi2ssl %eax, %xmm0
	cvtsi2ss %r10d, %xmm11
	cvtsi2ssl (%rsp), %xmm1
	cvtsi2ss -8(%rbp), %xmm6

# ==== cvtsi2sd: 32-bit source ====
	cvtsi2sdl %eax, %xmm5
	cvtsi2sd %r11d, %xmm12
	cvtsi2sdl (%rsp), %xmm7

# ==== cvtsi2ss: 64-bit source ====
	cvtsi2ssq %rax, %xmm2
	cvtsi2ssq %r12, %xmm13
	cvtsi2ssq (%rsp), %xmm3
	cvtsi2ssq -16(%rbp), %xmm8

# ==== cvtsi2sd: 64-bit source ====
	cvtsi2sdq %rax, %xmm9
	cvtsi2sdq %r13, %xmm14
	cvtsi2sdq (%rsp), %xmm4

# ==== cvttss2si: 32-bit and 64-bit destination ====
	cvttss2si %xmm0, %eax
	cvttss2si %xmm9, %r10d
	cvttss2si (%rsp), %r8d
	cvttss2siq %xmm1, %rax
	cvttss2siq %xmm10, %r11
	cvttss2siq (%rsp), %r9

# ==== cvttsd2si: 32-bit and 64-bit destination ====
	cvttsd2si %xmm2, %r14d
	cvttsd2si (%rbx), %r15d
	cvttsd2siq %xmm3, %r15
	cvttsd2siq (%rbx), %r12
