// FEATURES: pp.line
// MODE: compile-fail
// ORACLE: any
// C23 6.10.6p1: a string literal alone is not a valid #line operand; the
// digit-sequence form is required.
#line "foo"
int main(void) { return 0; }
