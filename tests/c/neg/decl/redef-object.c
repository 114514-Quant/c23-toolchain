// FEATURES: lang.diag.redecl
// MODE: compile-fail
// 6.7p3 - two definitions of the same object with initializers
int x = 1;
int x = 2;
