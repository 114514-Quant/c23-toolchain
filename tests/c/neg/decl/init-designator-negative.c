// FEATURES: lang.diag.syntax
// MODE: compile-fail
// 6.7.11 - an array designator index shall be nonnegative
int a[2] = { [-1] = 1 };
