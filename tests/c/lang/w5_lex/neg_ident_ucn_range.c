// FEATURES: lang.lex.identifiers
// MODE: compile-fail
// C23 6.4.3p2: a universal character name in an identifier shall not
// designate a character less than U+00A0 other than U+0024, U+0040, U+0060.
int \u009f;
int main(void) { return 0; }
