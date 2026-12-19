// FEATURES: lang.decl.vla lang.expr.const-expr
// MODE: compile-fail
// C23 6.6p7: array bounds at file scope shall be integer constant expressions
int n = 5;
int a[n];
