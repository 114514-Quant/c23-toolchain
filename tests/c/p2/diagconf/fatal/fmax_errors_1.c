// FEATURES: lang.diag.fatal-errors
// MODE: compile-fail
// CFLAGS: -fmax-errors=1
// DIAG: error: expected ';'
// NODIAG: error: .*undeclared
// -fmax-errors=1 reports at most one error.
int a = 1
int f(void) { return undeclared_x; }
