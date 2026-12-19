// FEATURES: lang.diag.multi-error lang.diag.syntax
// MODE: compile-fail
// DIAG: error: expected ';'
// DIAG: error: expected expression
// Two independent syntax errors in one translation unit: the driver
// reports both (one DIAG per error) instead of stopping at the first.
int a = 1
int f(void) { int x = ; return 0; }
