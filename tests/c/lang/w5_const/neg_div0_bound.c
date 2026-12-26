// FEATURES: lang.expr.const-expr
// MODE: compile-fail
// C23 6.6p5: evaluation of a constant expression shall not be undefined
int a[10 / 0];
