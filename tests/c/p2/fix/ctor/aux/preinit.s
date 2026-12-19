	.text
	.globl	preinit_fn
preinit_fn:
	movq	pimsg@GOTPCREL(%rip), %rax
	movq	%rax, %rdi
	call	puts@PLT
	ret

	.section	.rodata
pimsg:
	.asciz	"preinit"

	.section	.preinit_array,"aw",@init_array
	.quad	preinit_fn
