// FEATURES: pp.std-examples pp.va-opt
// MODE: compile-fail
// C23 6.10.4.1 EXAMPLE 2: H1 is ill-formed; a ## produced by __VA_OPT__
// may not appear at the beginning of a replacement list (6.10.4.3).
#define H1(X, ...) X __VA_OPT__(##) __VA_ARGS__
int x = H1(1, 2);
int main(void) { return 0; }
