// MODE: compile-fail
// CFLAGS: -std=c11 -pedantic-errors
// FEATURES: lang.std.pedantic-c23 lang.decl.static-assert-nomsg
// DIAG: ISO C
_Static_assert(1);
