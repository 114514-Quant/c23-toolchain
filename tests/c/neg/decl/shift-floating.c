// FEATURES: lang.diag.type-mismatch
// MODE: compile-fail
// 6.5.9 - each operand of << shall have integer type
int f(void) { return 1.0 << 2; }
