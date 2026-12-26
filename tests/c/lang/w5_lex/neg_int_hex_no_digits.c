// FEATURES: lang.lex.int-dec
// MODE: compile-fail
// C23 6.4.4.1p1: hexadecimal-constant requires at least one hex digit.
int x = 0x;
int main(void) { return x; }
