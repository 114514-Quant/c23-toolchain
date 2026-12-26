// FEATURES: lang.diag.multi-error
// MODE: compile-fail
// DIAG: error: .*';'
// DIAG: error: .*expression
// Both independent syntax errors must be reported (GCC reports both).
int a = 1
int f(void) { int x = ; return 0; }
