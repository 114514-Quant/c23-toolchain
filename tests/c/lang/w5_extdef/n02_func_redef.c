// FEATURES: lang.diag.redecl
// MODE: compile-fail
// ORACLE: clang
// Redefinition of a function (C23 6.9p4).
int f(void) { return 1; }
int f(void) { return 2; }
