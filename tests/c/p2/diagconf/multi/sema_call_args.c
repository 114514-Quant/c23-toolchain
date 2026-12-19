// FEATURES: lang.diag.call-args lang.diag.multi-error lang.diag.undeclared
// MODE: compile-fail
// DIAG: error: (wrong number of argument|too (many|few) argument)
// DIAG: error: .*undeclared
// A wrong argument count and an undeclared identifier are both reported.
int f(void);
int g(void) { f(1); return undeclared_c; }
