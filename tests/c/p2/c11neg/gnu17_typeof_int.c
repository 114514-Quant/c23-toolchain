// FEATURES: lang.std.gnu-ext-pre23 lang.std.c17-mode lang.decl.typeof
// MODE: run
// CFLAGS: -std=gnu17
typeof(int) x = 42;
int main(void){ printf("%d\n", x); return 0; }
