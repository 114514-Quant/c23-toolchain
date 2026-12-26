// FEATURES: lang.std.pedantic-c23 lang.std.c11-mode lang.std.c23-kw-as-ident
// MODE: compile-fail
// CFLAGS: -std=c11 -pedantic-errors
// `nullptr` is not a keyword in C11.
int main(void) { int *p = nullptr; return p != 0; }
