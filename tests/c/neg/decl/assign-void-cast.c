// FEATURES: lang.diag.type-mismatch
// MODE: compile-fail
// 6.5.17.2 - a void expression shall not be assigned to an int
void f(void);
void g(void) { int x; x = (void)f(); }
