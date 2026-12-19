// FEATURES: lang.std.pedantic-c23 lang.std.c11-mode lang.decl.typeof
// MODE: compile-fail
// CFLAGS: -std=c11 -pedantic-errors
// `typeof` is a C23 (and GNU) feature; strict C11 rejects it.
int main(void) { typeof(int) x = 1; return x - 1; }
