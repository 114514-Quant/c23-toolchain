// FEATURES: lang.expr.const-expr
// MODE: compile-fail
// C23 6.6p7: case labels shall be integer constant expressions, not variables
void f(int x, int y) { switch (x) { case y: break; } }
