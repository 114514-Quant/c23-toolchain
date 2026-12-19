// FEATURES: lang.std.gnu-ext-pre23 lang.std.c11-mode lang.gnu.typeof
// MODE: compile
// CFLAGS: -std=gnu11
__typeof__(int) x = 42;
int main(void){ return x-42; }
