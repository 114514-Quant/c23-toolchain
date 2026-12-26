// FEATURES: lang.std.pedantic-c23 lang.std.c17-mode lang.type.bitint
// MODE: compile-fail
// CFLAGS: -std=c17 -pedantic-errors
int main(void){ _BitInt(32) x = 1; return (int)x-1; }
