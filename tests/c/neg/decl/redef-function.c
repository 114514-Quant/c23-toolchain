// FEATURES: lang.diag.redecl
// MODE: compile-fail
// 6.9.1p3 - a function shall be defined only once
int f(void) { return 1; }
int f(void) { return 2; }
