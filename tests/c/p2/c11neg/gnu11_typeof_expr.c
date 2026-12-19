// FEATURES: lang.std.gnu-ext-pre23 lang.std.c11-mode lang.decl.typeof
// MODE: compile
// CFLAGS: -std=gnu11
int main(void){ int y = 3; typeof(y) z = y+1; return z-4; }
