// FEATURES: lang.diag.redecl
// MODE: compile-fail
// ORACLE: clang
// Identifier declared as a function, defined as an object (C23 6.9p1).
int f(void);
int f = 1;
