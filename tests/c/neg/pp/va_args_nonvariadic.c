// FEATURES: pp.va-args
// MODE: compile-fail
// ORACLE: any
#define A(x) __VA_ARGS__
int v[] = { A(1) };
