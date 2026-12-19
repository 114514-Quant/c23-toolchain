// FEATURES: lang.std.gnu-ext-pre23 lang.std.c11-mode lang.decl.attr-std
// MODE: compile
// CFLAGS: -std=gnu11
[[noreturn]] void f(void){ for(;;); }
int main(void){ return 0; }
