// FEATURES: lang.std.pedantic-c23 lang.lex.int-bin
// MODE: compile-fail
// CFLAGS: -std=c11 -pedantic-errors
// 6.4.4.1 - binary constants are a C23 feature; before C23 only a GNU extension
int x = 0b1010;
