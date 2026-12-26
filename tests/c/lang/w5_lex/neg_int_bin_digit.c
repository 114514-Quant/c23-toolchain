// FEATURES: lang.lex.int-dec
// MODE: compile-fail
// C23 6.4.4.1p1: binary-constant digits are 0/1; '2' is invalid.
int x = 0b102;
int main(void) { return x; }
