// FEATURES: lang.diag.redecl
// MODE: compile-fail
// ORACLE: clang
// Conflicting types for the same identifier (C23 6.2.7p2 via 6.9).
int x;
double x;
