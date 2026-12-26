// FEATURES: pp.line
// MODE: compile-fail
// ORACLE: any
// C23 6.10.6p1: #line requires a digit-sequence operand.
#line
int main(void) { return 0; }
