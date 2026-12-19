// FEATURES: lang.diag.type-mismatch
// MODE: compile-fail
// pointer << integer
int main(void) { int *p; return (int)(p << 1); }
