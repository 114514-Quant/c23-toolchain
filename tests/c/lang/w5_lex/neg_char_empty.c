// FEATURES: lang.lex.char-const
// MODE: compile-fail
// C23 6.4.4.4p1: a character-constant contains one or more characters.
char c = '';
int main(void) { return c; }
