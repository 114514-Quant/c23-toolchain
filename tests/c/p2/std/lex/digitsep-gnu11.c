// FEATURES: lang.std.pedantic-c23 lang.lex.digit-sep
// MODE: compile-fail
// CFLAGS: -std=gnu11
// digit separators are not a GNU extension: invalid in gnu11 too (like GCC 13)
int x = 1'000;
