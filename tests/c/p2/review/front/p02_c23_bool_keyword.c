// FEATURES: lang.lex.keywords lang.std.c23-mode
// In C23 bool is a keyword; redeclaring it as an identifier is an error
// (GCC 13 -std=c23 rejects).
// CFLAGS: -std=c23
// MODE: compile-fail
int bool = 1;
