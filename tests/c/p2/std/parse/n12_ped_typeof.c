// MODE: compile-fail
// CFLAGS: -std=c11 -pedantic-errors
// FEATURES: lang.std.pedantic-c23 lang.decl.typeof
// DIAG: ISO C
typeof(int) x;
