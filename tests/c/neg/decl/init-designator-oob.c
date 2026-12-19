// FEATURES: lang.diag.syntax
// MODE: compile-fail
// 6.7.11 - an array designator index shall be within the array bounds
int a[2] = { [5] = 1 };
