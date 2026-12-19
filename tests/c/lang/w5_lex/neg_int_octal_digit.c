// FEATURES: lang.lex.int-dec
// MODE: compile-fail
// C23 6.4.4.1p1: octal-constant digits are 0-7; '8' is invalid.
int x = 018;
int main(void) { return x; }
