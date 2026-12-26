// FEATURES: lang.diag.redecl
// MODE: compile-fail
// C23 6.7.6.4p6: each parameter shall be declared at most once.
int f(int a, int a) { return 0; }
