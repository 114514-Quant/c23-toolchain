// FEATURES: lang.std.pedantic-c23 lang.std.c11-mode lang.std.c23-kw-as-ident
// MODE: compile-fail
// CFLAGS: -std=c11 -pedantic-errors
// `true`/`false` are not keywords in C11 without <stdbool.h>.
int main(void) { int b = true; return b ? 0 : 1; }
