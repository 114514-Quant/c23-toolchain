// FEATURES: lang.expr.const-expr lang.decl.bitfield
// MODE: compile-fail
// C23 6.6p7: bit-field width shall be an integer constant expression
struct S { int f : 2.5; };
