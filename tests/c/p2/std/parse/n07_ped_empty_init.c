// MODE: compile-fail
// CFLAGS: -std=c11 -pedantic-errors
// FEATURES: lang.std.pedantic-c23 lang.init.empty-braces
// DIAG: ISO C does not allow empty initializer braces
int x = {};
