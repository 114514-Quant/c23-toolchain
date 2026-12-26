# Bit-fields: unit sharing, after a zero-width field, signed/unsigned,
# boundary bits 31/63, long long fields. bitOffset is DWARF 4 DW_AT_data_bit_offset
# semantics: bits from bit 0 of the containing record (Core/Debug.lean contract).
	.file 1 "t07.s"
	.text
	.globl main
main:
	ret

	.dbg_type Tint, base, int, 4, 5
	.dbg_type Tuint, base, unsigned int, 4, 7
	.dbg_type Tll, base, long long int, 8, 5
	.dbg_type Tull, base, unsigned long long int, 8, 7
# struct cross { int a:20; int b:20; };  SysV x86-64: an int bit-field never
# crosses its own 4-byte storage unit, so gcc puts b at byte 4 bit 0
	.dbg_type Tcross, struct, cross, 8, 1, a:Tint@0:20:0, b:Tint@4:20:32
# struct zw { int a:5; int :0; int b:5; };  the anonymous :0 forces b to byte 4
	.dbg_type Tzw, struct, zw, 8, 1, a:Tint@0:5:0, b:Tint@4:5:32
# struct sg { int s:4; unsigned u:28; };  signed and unsigned in one unit
	.dbg_type Tsg, struct, sg, 4, 1, s:Tint@0:4:0, u:Tuint@0:28:4
# struct edge { int a:31; int b:1; long long c:63; long long d:1; };
	.dbg_type Tedge, struct, edge, 16, 1, a:Tint@0:31:0, b:Tint@0:1:31, c:Tll@8:63:64, d:Tll@8:1:127
# struct w60 { unsigned long long x:60; unsigned long long y:4; };
	.dbg_type Tw60, struct, w60, 8, 1, x:Tull@0:60:0, y:Tull@0:4:60
	.globl v
v:
	.zero 16
	.dbg_var vcross, Tcross, addr, v, external=1, line=1
	.dbg_var vedge, Tedge, addr, v, external=1, line=2
	.dbg_func main, Tint
