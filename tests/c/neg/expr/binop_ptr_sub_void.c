// FEATURES: lang.diag.type-mismatch
// MODE: compile-fail
// subtraction involving a pointer to void
int main(void) { int *p; void *q; return (int)(p - q); }
