// FEATURES: lang.diag.qualifier
// MODE: compile-fail
// 6.7.4 - a const pointer object shall not be modified
int x;
int *const p = &x;
void g(void) { p = 0; }
