// FEATURES: lang.diag.redecl
// MODE: compile-fail
// 6.7p3 - the same identifier declared as object and as function
int f;
int f(void);
