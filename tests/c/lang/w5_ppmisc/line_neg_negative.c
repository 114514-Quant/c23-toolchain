// FEATURES: pp.line
// MODE: compile-fail
// ORACLE: any
// C23 6.10.6p1: the directive takes a digit-sequence, not a pp-number; "-1" is
// not a digit-sequence and does not match either allowed form after expansion.
#line -1
int main(void) { return 0; }
