// FEATURES: lang.diag.multi-error lang.diag.syntax
// MODE: compile-fail
// DIAG: error: expected ';'
// DIAG: error: expected expression
// DIAG: error: stray '@'
// Three front-end errors (two parser, one lexer) are all reported.
int a;
int b = 1
int f(void) { int x = ; return 0; }
int g(void) { return @; }
