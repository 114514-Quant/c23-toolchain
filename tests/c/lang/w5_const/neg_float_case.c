// FEATURES: lang.expr.const-expr
// MODE: compile-fail
// C23 6.6p7: case labels shall be integer constant expressions
void f(int x) { switch (x) { case 1.5: break; } }
