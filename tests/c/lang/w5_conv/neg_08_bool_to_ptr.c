// FEATURES: lang.type.pointer-conv lang.diag.type-mismatch
// MODE: compile-fail
// ORACLE: any
// neg: _Bool to pointer violates 6.5.16.1p1
int main(void) { _Bool b = 1; int *p = b; return p != 0; }
