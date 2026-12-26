// FEATURES: lang.lex.comments
// MODE: compile-fail
// C23 6.4.9p1: comments do not nest; the second */ is a stray token.
/* /* comments do not nest */ */
int main(void) { return 0; }
