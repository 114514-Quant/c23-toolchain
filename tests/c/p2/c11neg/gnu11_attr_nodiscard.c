// FEATURES: lang.std.gnu-ext-pre23 lang.std.c11-mode lang.decl.attr-std
// MODE: compile
// CFLAGS: -std=gnu11
[[nodiscard]] int f(void){ return 5; }
int main(void){ return f()-5; }
