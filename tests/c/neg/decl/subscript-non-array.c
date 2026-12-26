// FEATURES: lang.diag.type-mismatch
// MODE: compile-fail
// 6.5.3.1 - one operand of [] shall be a pointer
int main(void) { int x; x[0] = 1; return 0; }
