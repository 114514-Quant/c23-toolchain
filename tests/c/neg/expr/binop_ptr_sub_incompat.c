// FEATURES: lang.diag.type-mismatch
// MODE: compile-fail
// subtraction of pointers to incompatible types
int main(void) { int *p; double *q; return (int)(p - q); }
