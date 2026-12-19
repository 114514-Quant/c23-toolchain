// FEATURES: lang.std.pedantic-c23 lang.lex.digit-sep
// MODE: compile-fail
// CFLAGS: -std=c11 -pedantic-errors
// 6.4.4.1 - before C23 1'2'3 lexes as 1, '2', 3 - a syntax error
int x = 1'2'3;
