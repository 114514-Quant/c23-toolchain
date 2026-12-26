// FEATURES: lang.std.gnu-ext-pre23 lang.std.c17-mode lang.decl.typeof
// MODE: compile
// CFLAGS: -std=gnu17
int main(void){ int y = 3; typeof(y) z = y+1; return z-4; }
