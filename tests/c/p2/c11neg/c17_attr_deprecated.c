// FEATURES: lang.std.pedantic-c23 lang.std.c17-mode lang.decl.attr-std
// MODE: compile-fail
// CFLAGS: -std=c17 -pedantic-errors
[[deprecated]] int f(void){ return 0; }
int main(void){ return 0; }
