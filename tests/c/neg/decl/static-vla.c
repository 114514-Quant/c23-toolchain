// FEATURES: lang.diag.syntax
// MODE: compile-fail
// 6.7.7.2 - a variably modified object shall not have static storage
void f(int n) { static int a[n]; }
