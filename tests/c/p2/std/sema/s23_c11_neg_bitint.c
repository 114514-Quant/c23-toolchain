// FEATURES: lang.std.pedantic-c23 lang.std.c11-mode lang.type.bitint
// MODE: compile-fail
// CFLAGS: -std=c11 -pedantic-errors
// `_BitInt` is a C23 feature.
int main(void) { _BitInt(32) x = 1; return (int)x - 1; }
