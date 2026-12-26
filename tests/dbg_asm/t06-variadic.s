# Variadic subroutine type and pointer-to-function.
	.file 1 "t06.s"
	.text
	.globl main
main:
	ret

	.dbg_type Tint, base, int, 4, 5
	.dbg_type Tchar, base, char, 1, 6
# int printf(const char *, ...);
	.dbg_type Tcchar, const, Tchar
	.dbg_type Tpcchar, pointer, Tcchar
	.dbg_type Tprintf, func, Tint, 1, 1, Tpcchar
# int (*fp)(int, ...);
	.dbg_type Tfv, func, Tint, 1, 1, Tint
	.dbg_type Tpfv, pointer, Tfv
	.dbg_var fp, Tpfv, addr, fp, external=1, line=2
	.dbg_func main, Tint
