// FEATURES: lang.std.pedantic-c23 lang.std.c11-mode lang.decl.attr-std
// MODE: compile-fail
// CFLAGS: -std=c11 -pedantic-errors
int main(void){ [[maybe_unused]] int x = 1; return 0; }
