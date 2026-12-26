// FEATURES: lang.diag.constraint-assign
// MODE: compile-fail
// ORACLE: clang
// assignment of an integer to a function pointer
int f(void);
int main(void) { int (*fp)(void); fp = 1; return 0; }
