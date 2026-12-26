// FEATURES: lang.diag.redecl
// MODE: compile-fail
// 6.7p3 - redeclaration with a different return type
int f(void);
void f(void) { }
