// MODE: compile-fail
// CFLAGS: -std=c11 -pedantic-errors
// FEATURES: lang.std.pedantic-c23
// DIAG: ISO C does not support
[[deprecated]] int x;
