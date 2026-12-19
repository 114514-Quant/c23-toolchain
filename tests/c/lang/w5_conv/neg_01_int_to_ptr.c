// FEATURES: lang.type.pointer-conv lang.diag.type-mismatch
// MODE: compile-fail
// ORACLE: any
// 6.5.16.1p1: initializing a pointer from an int (not a null pointer
// constant) violates the constraint; 6.3.2.3
int main(void) { int *p = 1; return p != 0; }
