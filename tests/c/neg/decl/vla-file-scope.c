// FEATURES: lang.diag.syntax
// MODE: compile-fail
// 6.7.7.2 - a variably modified type shall not appear at file scope
int n = 3;
int a[n];
