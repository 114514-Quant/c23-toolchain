// FEATURES: lang.std.gnu-ext-pre23 lang.std.c11-mode lang.decl.attr-std
// MODE: compile
// CFLAGS: -std=gnu11
int main(void){ [[maybe_unused]] int x = 1; return 0; }
