# Subroutine types, formal parameters, nested variables.
	.file 1 "t05.s"
	.text
	.globl add
add:
	.loc 1 2 1
	pushq %rbp
	movq %rsp, %rbp
	.loc 1 2 14
	movl %edi, -4(%rbp)
	movl %esi, -8(%rbp)
	.loc 1 3 9
	movl -4(%rbp), %eax
	addl -8(%rbp), %eax
	.loc 1 4 1
	popq %rbp
	ret
	.globl main
main:
	.loc 1 6 1
	pushq %rbp
	movq %rsp, %rbp
	.loc 1 7 13
	movl $1, %edi
	movl $2, %esi
	call add
	.loc 1 8 1
	popq %rbp
	ret

	.dbg_type Tint, base, int, 4, 5
# int add(int a, int b) { int s; ... }
	.dbg_type Tadd, func, Tint, 0, 1, Tint, Tint
	.dbg_func add, Tadd
	.dbg_var a, Tint, breg, 5, -4, func=add, param=1, line=2
	.dbg_var b, Tint, breg, 4, -8, func=add, param=1, line=2
	.dbg_var s, Tint, breg, 6, -12, func=add, line=3
# int main(void)
	.dbg_type Tmain, func, Tint, 0, 1
	.dbg_func main, Tmain
	.dbg_var r, Tint, breg, 6, -16, func=main, line=7
