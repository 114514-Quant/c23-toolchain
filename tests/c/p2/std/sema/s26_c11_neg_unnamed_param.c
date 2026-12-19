// FEATURES: lang.std.pedantic-c23 lang.std.c11-mode
// MODE: compile-fail
// CFLAGS: -std=c11 -pedantic-errors
// Unnamed parameters of a function *definition* are a C23 feature; C11
// requires every parameter to be named.
int f(int) { return 0; }
int main(void) { return f(1); }
