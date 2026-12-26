// FEATURES: lang.diag.fatal-errors
// MODE: compile-fail
// CFLAGS: -fmax-errors=2
// DIAG: error: expected ';'
// DIAG: error: .*undeclared
// -fmax-errors=2 still reports both independent errors.
int a = 1
int f(void) { return undeclared_x; }
