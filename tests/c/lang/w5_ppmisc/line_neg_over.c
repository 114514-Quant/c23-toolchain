// FEATURES: pp.line
// MODE: compile-fail
// ORACLE: none
// C23 6.10.6p4: the digit-sequence shall specify a decimal integer between 1 and
// 2147483647; 2147483648 is out of range. (clang 15 only warns; see line_neg_zero.c)
#line 2147483648
int main(void) { return 0; }
