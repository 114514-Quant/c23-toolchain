// FEATURES: lang.decl.enum lang.expr.const-expr
// MODE: compile-fail
// C23 6.6p3: constant expressions shall not contain function-call operators
int f(void);
enum E { X = f() };
