// FEATURES: lang.std.pedantic-c23 lang.lex.char-prefix
// MODE: compile-fail
// CFLAGS: -std=c11 -pedantic-errors
// 6.4.4.4 - u8 character constants are a C23 feature
int c = u8'a';
