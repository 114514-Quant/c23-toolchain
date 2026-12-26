// FEATURES: lang.diag.constraint-assign
// MODE: compile-fail
// 6.5.17.2 - an array is not a modifiable lvalue
int main(void) { int a[3], b[3]; a = b; return 0; }
