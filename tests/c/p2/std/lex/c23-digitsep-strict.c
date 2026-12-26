// FEATURES: lang.std.c23-mode lang.lex.digit-sep
// MODE: compile
// CFLAGS: -std=c2x
// strict ISO C23: digit separators are standard, valid without GNU extensions
int x = 1'000'000;
