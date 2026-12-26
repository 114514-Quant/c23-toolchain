// FEATURES: lang.diag.type-mismatch
// MODE: compile-fail
// 6.5.3.2 - the operand of unary * shall be a pointer
int main(void) { int x; return *x; }
