// FEATURES: lang.diag.syntax
// MODE: compile-fail
// 6.8.6.4 - a non-void function shall not return without a value
int f(void) { return; }
