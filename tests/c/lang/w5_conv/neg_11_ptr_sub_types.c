// FEATURES: lang.expr.pointer-arith lang.diag.type-mismatch
// MODE: compile-fail
// ORACLE: any
// neg: a - b with int* and double* violates 6.5.6p3 (compatible types)
int main(void) { int *a = 0; double *b = 0; return (int)(a - b); }
