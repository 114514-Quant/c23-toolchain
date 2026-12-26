// FEATURES: lang.diag.lvalue
// MODE: compile-fail
// arrays are not modifiable lvalues
int main(void) { int a[3], b[3]; a = b; return 0; }
