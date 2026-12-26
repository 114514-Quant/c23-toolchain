// FEATURES: lang.diag.fatal-errors
// MODE: compile-fail
// CFLAGS: -Wfatal-errors
// DIAG: error: expected ';'
// NODIAG: error: .*undeclared
// -Wfatal-errors stops at the first error: the undeclared identifier on
// the later line is not reported.
int a = 1
int f(void) { return undeclared_x; }
