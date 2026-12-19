// FEATURES: lang.lex.keywords
// MODE: compile-fail
// C23 6.4.1p2: bool is a keyword and shall not be used as an identifier.
int bool;
int main(void) { return 0; }
