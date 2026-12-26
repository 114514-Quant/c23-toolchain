// FEATURES: lang.std.pedantic-c23 lang.std.c11-mode lang.type.enum-fixed
// MODE: compile-fail
// CFLAGS: -std=c11 -pedantic-errors
// Fixed underlying type for enums is a C23 feature.
enum e : int { a = 1 };
int main(void) { return (int)a - 1; }
