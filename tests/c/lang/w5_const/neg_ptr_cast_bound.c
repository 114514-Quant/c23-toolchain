// FEATURES: lang.expr.const-expr
// MODE: compile-fail
// C23 6.6p4: an integer constant expression may not convert a pointer to an integer
int g;
int a[(int)(long)&g];
