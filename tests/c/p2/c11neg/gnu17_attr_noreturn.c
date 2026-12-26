// FEATURES: lang.std.gnu-ext-pre23 lang.std.c17-mode lang.decl.attr-std
// MODE: compile
// CFLAGS: -std=gnu17
[[noreturn]] void f(void){ for(;;); }
int main(void){ return 0; }
