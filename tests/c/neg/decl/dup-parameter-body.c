// FEATURES: lang.diag.redecl
// MODE: compile-fail
// 6.9.1p5 - a parameter name shall not be redeclared in the function body
void f(int a) { int a; }
