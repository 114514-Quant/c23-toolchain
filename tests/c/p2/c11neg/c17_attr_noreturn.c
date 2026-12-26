// FEATURES: lang.std.pedantic-c23 lang.std.c17-mode lang.decl.attr-std lang.decl.noreturn
// MODE: compile-fail
// CFLAGS: -std=c17 -pedantic-errors
[[noreturn]] void f(void){ for(;;); }
int main(void){ return 0; }
