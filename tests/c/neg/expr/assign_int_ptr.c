// FEATURES: lang.diag.constraint-assign
// MODE: compile-fail
// ORACLE: clang
// assignment of a pointer to an integer
int main(void) { int x; int *p; x = p; return 0; }
