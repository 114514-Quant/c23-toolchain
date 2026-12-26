# fenv.s — x87/SSE floating-point environment helpers. lean-c23 W4-LIBC-FENV.
#
# Replaces the GCC/clang builtins __builtin_ia32_stmxcsr / __builtin_ia32_ldmxcsr
# that c23cc does not implement (and should not): these are small System V leaf
# functions, integer argument in edi, result in eax.  The 128-byte red zone
# below %rsp holds the memory operand, so the functions stay leafs with no
# stack prologue.
#
# The x87/SSE environment instructions stmxcsr, ldmxcsr, fnstsw and fnclex are
# not in the c23cc assembler either, so they are emitted as their fixed raw
# encodings (identical bytes under GNU as / clang); fnstcw and fldcw are
# supported natively and written in plain AT&T syntax.

	.text

# unsigned int __c23_get_mxcsr(void)
	.globl	__c23_get_mxcsr
	.type	__c23_get_mxcsr, @function
__c23_get_mxcsr:
	.byte	15, 174, 92, 36, 252	# stmxcsr -4(%rsp): 0F AE 5C 24 FC
	movl	-4(%rsp), %eax
	ret

# void __c23_set_mxcsr(unsigned int)
	.globl	__c23_set_mxcsr
	.type	__c23_set_mxcsr, @function
__c23_set_mxcsr:
	movl	%edi, -4(%rsp)
	.byte	15, 174, 84, 36, 252	# ldmxcsr -4(%rsp): 0F AE 54 24 FC
	ret

# unsigned int __c23_fnstsw(void)
	.globl	__c23_fnstsw
	.type	__c23_fnstsw, @function
__c23_fnstsw:
	.byte	221, 124, 36, 254	# fnstsw -2(%rsp): DD /7 = DD 7C 24 FE (DF /7 would be fistp m64)
	movzwl	-2(%rsp), %eax
	ret

# unsigned int __c23_fnstcw(void)
	.globl	__c23_fnstcw
	.type	__c23_fnstcw, @function
__c23_fnstcw:
	fnstcw	-2(%rsp)
	movzwl	-2(%rsp), %eax
	ret

# void __c23_fldcw(unsigned int)
	.globl	__c23_fldcw
	.type	__c23_fldcw, @function
__c23_fldcw:
	movl	%edi, -4(%rsp)
	fldcw	-4(%rsp)
	ret

# void __c23_fnclex(void)
	.globl	__c23_fnclex
	.type	__c23_fnclex, @function
__c23_fnclex:
	.byte	155, 219, 226		# fnclex: 9B DB E2
	ret

	.section	.note.GNU-stack,"",@progbits
