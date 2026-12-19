// FEATURES: lang.lex.int-dec
// MODE: compile-fail
// C23 6.4.4.1p1: integer-suffix is u/U plus l/L/ll/LL (and wb/uwb); "uu" is not.
int x = 5uu;
int main(void) { return x; }
