// FEATURES: lang.lex.string-lit
// MODE: compile-fail
// C23 6.4.5p1: a string literal is a sequence terminated by a closing quote.
char *s = "abc;
int main(void) { return 0; }
