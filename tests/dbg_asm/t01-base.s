# Base types, a global variable, a static variable, a TLS variable.
	.file 1 "t01.s"
	.text
	.globl main
main:
	.loc 1 5 1
	pushq %rbp
	movq %rsp, %rbp
	.loc 1 6 5
	movl $3, %eax
	.loc 1 7 1
	popq %rbp
	ret

# --- DWARF type records ---
	.dbg_type Tint, base, int, 4, 5
	.dbg_type Tuns, base, unsigned, 4, 7
	.dbg_type Tchar, base, char, 1, 6
	.dbg_type Tlong, base, long int, 8, 5
	.dbg_type Tdouble, base, double, 8, 4

# --- variables ---
# int g = 3;                 -> .data, external
	.dbg_var g, Tint, addr, g, external=1, line=1
# static int s;              -> .bss, local
	.dbg_var s, Tint, addr, s, line=2
# __thread int t;            -> .tdata
	.dbg_var t, Tint, tls, t, external=1, line=3
# register-resident parameter-like local: main's frame
	.dbg_var loc, Tint, breg, 6, -8, func=main, line=6
	.dbg_func main, Tmain
	.dbg_type Tmain, base, int, 4, 5
