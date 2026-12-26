# Struct, union, bit-field, recursive and incomplete records.
	.file 1 "t03.s"
	.text
	.globl main
main:
	ret

	.dbg_type Tint, base, int, 4, 5
	.dbg_type Tuns, base, unsigned int, 4, 7
# struct node { int v; struct node *next; };  (recursive via pointer)
	.dbg_type Tnode, struct, node, 16, 1, v:Tint@0, next:Tpnode@8
	.dbg_type Tpnode, pointer, Tnode
# union { int i; unsigned u; };  (anonymous)
	.dbg_type Tu, union, , 4, 1, i:Tint@0, u:Tuns@0
# struct bits { int a:3; unsigned b:5; int c; };
	.dbg_type Tbits, struct, bits, 8, 1, a:Tint@0:3:0, b:Tuns@0:5:3, c:Tint@4
# struct fwd;  (incomplete)
	.dbg_type Tfwd, struct, fwd, 0, 0
	.dbg_var n, Tnode, addr, n, external=1, line=1
	.dbg_var u, Tu, addr, u, external=1, line=2
	.dbg_var b, Tbits, addr, b, external=1, line=3
	.dbg_var fp, Tpfwd, addr, fp, external=1, line=4
	.dbg_type Tpfwd, pointer, Tfwd
	.dbg_func main, Tint
