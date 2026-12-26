// FEATURES: lang.diag.type-mismatch
// MODE: compile-fail
// 6.5.3 - the . operator requires a struct or union operand
int main(void) { int x; return x.a; }
