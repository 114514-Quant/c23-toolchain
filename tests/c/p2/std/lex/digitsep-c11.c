// FEATURES: lang.std.pedantic-c23 lang.lex.digit-sep
// MODE: compile-fail
// CFLAGS: -std=c11 -pedantic-errors
// 6.4.4.1 - digit separators are C23-only; before C23 ' starts a character constant
int x = 1'000;
