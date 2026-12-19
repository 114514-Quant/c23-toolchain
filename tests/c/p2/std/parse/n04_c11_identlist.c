// MODE: compile-fail
// CFLAGS: -std=c11
// FEATURES: lang.std.nonproto-decl
// DIAG: identifier list in a function declarator that is not part of a definition
int f(a, b);
