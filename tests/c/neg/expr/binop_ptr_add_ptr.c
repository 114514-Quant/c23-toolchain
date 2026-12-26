// FEATURES: lang.diag.type-mismatch
// MODE: compile-fail
// pointer + pointer
int main(void) { int *p, *q; return (int)(p + q); }
