// FEATURES: lang.expr.const-expr
// MODE: compile-fail
// C23 6.6p7: array bounds shall be integer constant expressions
int a[2.5];
