// FEATURES: lang.diag.redecl
// MODE: compile-fail
// ORACLE: clang
// Two definitions of the same object with initializers (C23 6.9p2).
int x = 1;
int x = 2;
