// FEATURES: lang.diag.lvalue
// MODE: compile-fail
// ORACLE: any
// neg: assignment to a cast expression violates 6.5.16p1 (modifiable lvalue)
int main(void) { int x = 0; (int)x = 5; return x; }
