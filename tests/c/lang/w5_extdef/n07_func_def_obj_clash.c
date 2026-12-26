// FEATURES: lang.diag.redecl
// MODE: compile-fail
// ORACLE: clang
// Identifier defined as a function, redefined as an object (C23 6.9p1).
int f(void) { return 0; }
int f = 2;
