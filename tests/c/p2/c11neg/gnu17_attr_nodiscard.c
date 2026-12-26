// FEATURES: lang.std.gnu-ext-pre23 lang.std.c17-mode lang.decl.attr-std
// MODE: compile
// CFLAGS: -std=gnu17
[[nodiscard]] int f(void){ return 5; }
int main(void){ return f()-5; }
