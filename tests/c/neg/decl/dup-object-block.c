// FEATURES: lang.diag.redecl
// MODE: compile-fail
// 6.2.1 - one identifier shall not name two objects in the same scope
void f(void) { int x, x; }
