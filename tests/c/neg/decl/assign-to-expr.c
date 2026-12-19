// FEATURES: lang.diag.lvalue
// MODE: compile-fail
// 6.5.17 - the left operand of = shall be a modifiable lvalue
int main(void) { int x = 1; x + 1 = 2; return 0; }
