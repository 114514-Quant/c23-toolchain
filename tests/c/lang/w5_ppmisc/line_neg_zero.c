// FEATURES: pp.line
// MODE: compile-fail
// ORACLE: none
// C23 6.10.6p4: the digit-sequence shall specify a decimal integer between 1 and
// 2147483647; 0 is out of range. (clang 15 only warns here and the oracle
// harness passes -w, so the rejection cannot be auto-verified; gcc -pedantic-errors
// rejects.)
#line 0
int main(void) { return 0; }
