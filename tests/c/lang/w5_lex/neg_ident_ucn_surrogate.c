// FEATURES: lang.lex.identifiers
// MODE: compile-fail
// C23 6.4.3p2: a universal character name shall not designate a character
// in the range D800-DFFF (surrogates).
int \ud800;
int main(void) { return 0; }
