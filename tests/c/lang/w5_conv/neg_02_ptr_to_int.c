// FEATURES: lang.type.pointer-conv lang.diag.type-mismatch
// MODE: compile-fail
// ORACLE: any
// neg: pointer to int without a cast violates 6.5.16.1p1; 6.3.2.3
int main(void) { int x = (void *)0; return x; }
