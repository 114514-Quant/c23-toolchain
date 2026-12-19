// FEATURES: lang.diag.constraint-assign
// MODE: compile-fail
// ORACLE: clang
// assignment of an integer to a pointer (only null pointer constants convert)
int main(void) { int *p; p = 1; return 0; }
