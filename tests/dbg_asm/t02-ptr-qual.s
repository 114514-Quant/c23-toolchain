# Pointer, qualifier, and typedef records.
	.file 1 "t02.s"
	.text
	.globl main
main:
	ret

	.dbg_type Tint, base, int, 4, 5
# int *p;
	.dbg_type Tpint, pointer, Tint
# const int *volatile q;
	.dbg_type Tcint, const, Tint
	.dbg_type Tvcint, volatile, Tcint
# typedef int myint;  const myint *r;
	.dbg_type Tmyint, typedef, myint, Tint
	.dbg_type Tcmy, const, Tmyint
	.dbg_type Tpcmy, pointer, Tcmy
# _Atomic int and restrict
	.dbg_type Taint, atomic, Tint
	.dbg_type Trr, restrict, Tint
	.dbg_var p, Tpint, addr, p, external=1, line=1
	.dbg_var q, Tvcint, addr, q, external=1, line=2
	.dbg_var r, Tpcmy, addr, r, external=1, line=3
	.dbg_func main, Tint
