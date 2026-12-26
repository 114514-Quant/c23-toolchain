// FEATURES: lang.lex.float-dec
// MODE: compile-fail
// C23 6.4.4.2p1: floating-suffix is f/F/l/L only; "ff" is invalid.
double d = 1.5ff;
int main(void) { return (int)d; }
