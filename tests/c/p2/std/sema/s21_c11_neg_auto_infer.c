// FEATURES: lang.std.pedantic-c23 lang.std.c11-mode lang.decl.auto
// MODE: compile-fail
// CFLAGS: -std=c11 -pedantic-errors
// C23 `auto` type inference does not exist in C11 (auto is only a storage class).
int main(void) { auto x = 1; return x - 1; }
