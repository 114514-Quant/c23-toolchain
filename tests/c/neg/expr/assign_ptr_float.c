// FEATURES: lang.diag.constraint-assign
// MODE: compile-fail
// assignment of a floating value to a pointer
int main(void) { int *p; p = 1.0; return 0; }
