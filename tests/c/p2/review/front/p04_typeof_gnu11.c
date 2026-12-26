// FEATURES: lang.decl.typeof lang.std.gnu-ext-pre23
// In gnu11 mode typeof is silently accepted (no pedantic diagnostic).
// CFLAGS: -std=gnu11
// MODE: compile
typeof(int) x = 1;
int main(void) { return x - 1; }
