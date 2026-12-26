// FEATURES: lang.diag.type-mismatch
// MODE: compile-fail
// 6.5.17.2 - a void expression shall not initialize an int
void f(void);
int x = f();
