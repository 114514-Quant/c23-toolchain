// FEATURES: lang.diag.redecl
// MODE: compile-fail
// 6.9.1p5 - the same identifier shall not name two parameters
void f(int a, int a) { }
