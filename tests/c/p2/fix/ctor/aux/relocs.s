	.text
	.globl	sctor
sctor:
	movq	msg@GOTPCREL(%rip), %rax
	movq	%rax, %rdi
	call	puts@PLT
	ret

	.section	.rodata
msg:
	.asciz	"sctor"

	.section	.init_array,"aw",@init_array
	.quad	sctor
