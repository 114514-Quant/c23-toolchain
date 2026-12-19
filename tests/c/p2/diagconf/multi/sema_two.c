// FEATURES: lang.diag.multi-error lang.diag.redecl lang.diag.undeclared
// MODE: compile-fail
// DIAG: error: redefinition of 'x'
// DIAG: error: .*undeclared
// A redefinition error and an undeclared-identifier error are both
// reported in one compile.
int x = 1;
int x = 2;
int f(void) { return undeclared_a; }
