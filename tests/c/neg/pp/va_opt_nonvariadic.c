// FEATURES: pp.va-opt
// MODE: compile-fail
// ORACLE: any
#define V(x) __VA_OPT__(x)
int v = V(1);
