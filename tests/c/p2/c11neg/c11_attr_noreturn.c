// FEATURES: lang.std.pedantic-c23 lang.std.c11-mode lang.decl.attr-std lang.decl.noreturn
// MODE: compile-fail
// CFLAGS: -std=c11 -pedantic-errors
[[noreturn]] void f(void){ for(;;); }
int main(void){ return 0; }
