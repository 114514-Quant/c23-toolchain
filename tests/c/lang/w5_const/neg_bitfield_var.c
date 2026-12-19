// FEATURES: lang.expr.const-expr lang.decl.bitfield
// MODE: compile-fail
// C23 6.6p7: bit-field width shall be an integer constant expression, not a variable
void f(int n) { struct S { int b : n; }; }
