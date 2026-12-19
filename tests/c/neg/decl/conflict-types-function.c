// FEATURES: lang.diag.redecl
// MODE: compile-fail
// 6.7p3 - redeclaration with an incompatible parameter type
int f(double);
int f(int);
