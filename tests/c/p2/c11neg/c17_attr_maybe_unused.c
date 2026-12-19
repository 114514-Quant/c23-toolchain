// FEATURES: lang.std.pedantic-c23 lang.std.c17-mode lang.decl.attr-std
// MODE: compile-fail
// CFLAGS: -std=c17 -pedantic-errors
int main(void){ [[maybe_unused]] int x = 1; return 0; }
