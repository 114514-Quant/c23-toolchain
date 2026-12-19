// FEATURES: lang.diag.redecl
// MODE: compile-fail
// ORACLE: clang
// K&R (old-style) definitions were removed in C23 (was 6.9.5 in C17).
int f(a) int a; { return a; }
