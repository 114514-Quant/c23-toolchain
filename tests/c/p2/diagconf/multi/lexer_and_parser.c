// FEATURES: lang.diag.multi-error lang.diag.syntax
// MODE: compile-fail
// DIAG: error: expected ';'
// DIAG: error: expected expression
// DIAG: error: stray '@'
// A lexer error and two parser errors in one file: all are reported.
int a = 1
int f(void) { int x = ; return 0; }
int g(void) { return @; }
