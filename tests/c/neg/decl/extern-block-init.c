// FEATURES: lang.diag.syntax
// MODE: compile-fail
// 6.7.1 - a block-scope extern declaration shall not have an initializer
void f(void) { extern int x = 1; }
