// FEATURES: lang.lex.float-dec
// MODE: compile-fail
// C23 6.4.4.2p1: hexadecimal-floating-constant requires a binary-exponent-part.
double d = 0x1.5;
int main(void) { return (int)d; }
