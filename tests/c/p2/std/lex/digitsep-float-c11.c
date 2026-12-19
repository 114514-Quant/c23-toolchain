// FEATURES: lang.std.pedantic-c23 lang.lex.digit-sep
// MODE: compile-fail
// CFLAGS: -std=c11 -pedantic-errors
// before C23 1'000.5 lexes as 1 and an unterminated character constant
double d = 1'000.5;
