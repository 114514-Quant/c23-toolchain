// FEATURES: lang.diag.lvalue
// MODE: compile-fail
// assignment to an arithmetic expression (not an lvalue)
int main(void) { int x = 1; x + 1 = 2; return 0; }
