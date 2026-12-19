// FEATURES: lang.diag.lvalue
// MODE: compile-fail
// 6.5.17 - the left operand of = shall be a modifiable lvalue
int f(void);
void g(void) { f() = 3; }
