// FEATURES: pp.line
// MODE: compile-fail
// ORACLE: any
// C23 6.10.6p5: after macro expansion the directive must match
// "digit-sequence" or "digit-sequence s-char-sequence"; a second number does not.
#line 100 200
int main(void) { return 0; }
