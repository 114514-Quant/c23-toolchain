// FEATURES: lang.std.pedantic-c23 lang.std.c11-mode lang.decl.attr-std
// MODE: compile-fail
// CFLAGS: -std=c11 -pedantic-errors
[[nodiscard]] int f(void){ return 0; }
int main(void){ return f(); }
