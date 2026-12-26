// FEATURES: lang.diag.redecl
// MODE: compile-fail
// 6.8.1 - a label name shall not be reused in the same function
int f(void) { goto x; x: x: return 0; }
