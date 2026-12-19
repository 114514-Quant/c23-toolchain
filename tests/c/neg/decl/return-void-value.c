// FEATURES: lang.diag.syntax
// MODE: compile-fail
// 6.8.6.4 - a void function shall not return a value
void f(void) { return 1; }
