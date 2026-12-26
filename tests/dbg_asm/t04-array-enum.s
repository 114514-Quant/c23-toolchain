# Array and enumeration records.
	.file 1 "t04.s"
	.text
	.globl main
main:
	ret

	.dbg_type Tint, base, int, 4, 5
	.dbg_type Tchar, base, char, 1, 6
# int a[10];
	.dbg_type Ta, array, Tint, 10
# char m[3][4];  (array of arrays)
	.dbg_type Trow, array, Tchar, 4
	.dbg_type Tm, array, Trow, 3
# int dyn[];  (unknown bound)
	.dbg_type Tdyn, array, Tint,
# enum color { RED = -1, GREEN, BLUE = 5 };
	.dbg_type Tcolor, enum, color, 4, , RED=-1, GREEN=0, BLUE=5
# anonymous enum
	.dbg_type Tanon, enum, , 4, , A=0, B=1
	.dbg_var a, Ta, addr, a, external=1, line=1
	.dbg_var m, Tm, addr, m, external=1, line=2
	.dbg_var c, Tcolor, addr, c, external=1, line=3
	.dbg_func main, Tint
