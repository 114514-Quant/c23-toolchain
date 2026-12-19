// FEATURES: lang.diag.constraint-assign
// MODE: compile-fail
// ORACLE: clang
// integer initializing a pointer object
int main(void) { int *p = 1; return 0; }
