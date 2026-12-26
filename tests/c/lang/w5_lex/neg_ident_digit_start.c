// FEATURES: lang.lex.identifiers
// MODE: compile-fail
// C23 6.4.2.1: an identifier begins with a nondigit; "3d" is a pp-number.
int 3d;
int main(void) { return 0; }
