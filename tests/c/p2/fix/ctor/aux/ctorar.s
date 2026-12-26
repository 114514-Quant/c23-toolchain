	.text
	.globl	arc_ping
arc_ping:
	subq	$8, %rsp			/* keep %rsp 16-byte aligned at the call (SysV ABI) */
	leaq	pmsg(%rip), %rdi
	call	puts@PLT
	addq	$8, %rsp
	ret

	.globl	arc_ctor
arc_ctor:
	subq	$8, %rsp
	leaq	cmsg(%rip), %rdi
	call	puts@PLT
	addq	$8, %rsp
	ret

	.section	.rodata
pmsg:
	.asciz	"arc-ping"
cmsg:
	.asciz	"arc-ctor"

	.section	.init_array,"aw",@init_array
	.quad	arc_ctor

	.section	.note.GNU-stack,"",@progbits
