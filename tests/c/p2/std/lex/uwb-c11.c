// FEATURES: lang.std.pedantic-c23 lang.lex.bitint-suffix
// MODE: compile-fail
// CFLAGS: -std=c11 -pedantic-errors
// 6.4.4.1 - the bit-precise integer suffixes wb/uwb are a C23 feature
unsigned x = 42uwb;
