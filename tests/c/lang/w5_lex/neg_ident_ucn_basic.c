// FEATURES: lang.lex.identifiers
// MODE: compile-fail
// C23 6.4.3p2: a universal character name in an identifier shall not
// designate a character in the basic source character set (U+0041 'A').
int \u0041;
int main(void) { return 0; }
