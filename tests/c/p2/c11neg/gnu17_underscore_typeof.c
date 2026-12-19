// FEATURES: lang.std.gnu-ext-pre23 lang.std.c17-mode lang.gnu.typeof
// MODE: compile
// CFLAGS: -std=gnu17
__typeof__(int) x = 42;
int main(void){ return x-42; }
